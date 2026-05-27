/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */

#include "hdmicecMock.h"
#include "periodicrebootMock.h"
#include "pmmMock.h"

using ::testing::_;
using ::testing::DoAll;
using ::testing::InSequence;
using ::testing::Return;
using ::testing::SetArgPointee;
using ::testing::Truly;

namespace {

class AppEngineHdmicecMocks
    : public ::testing::NiceMock<AppEngine_hdmicecMock>,
      public ::testing::NiceMock<AppEngine_periodicRebootMock>,
      public ::testing::NiceMock<AppEngine_pmmMock>
{
};

class AppEngineHdmicecTest : public EvoBaseFixture<AppEngineHdmicecMocks>
{
public:
    void SetUp() override {}
    void TearDown() override {}
};

} /* namespace */

/**
 * @Test Case Number: 1
 * @brief: Validate HDMI_CEC_Init loads storage and client configuration.
 * @details: Ensures init reads persisted CEC values and updates cache.
 * @param[in]    : None
 * @return       : None
 **/
TEST_F(AppEngineHdmicecTest, HDMI_CEC_Init_LoadsConfigFromStorage_positive)
{
    STORAGE_NVRAM_HDMI_CEC_SETTINGS nvram_settings = { (BOOLEAN)TRUE, (BOOLEAN)FALSE };
    HDMI_CEC_CONFIG client_config = { (BOOLEAN)FALSE, (BOOLEAN)TRUE, (BOOLEAN)FALSE };
    BOOLEAN cec_enabled = (BOOLEAN)FALSE;
    BOOLEAN one_touch_play_enabled = (BOOLEAN)TRUE;

    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageGetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(nvram_settings), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        CLIENT_GetHdmiCecConfig(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(client_config), Return(OK)));

    HDMI_CEC_Init();

    EXPECT_EQ(OK, ENGAPIHdmiCecIsEnabled(&cec_enabled));
    EXPECT_EQ((BOOLEAN)TRUE, cec_enabled);
    EXPECT_EQ(OK,
        ENGAPIHdmiCecIsOneTouchPlayEnabled(&one_touch_play_enabled));
    EXPECT_EQ((BOOLEAN)FALSE, one_touch_play_enabled);
}

/**
 * @Test Case Number: 2
 * @brief: Validate HDMI_CEC_Init handles storage read failure.
 * @details: Ensures client config read still executes and cached values remain.
 * @param[in]    : None
 * @return       : None
 **/
TEST_F(AppEngineHdmicecTest,
    HDMI_CEC_Init_SecondReadFailsPreservesCachedValues_negative)
{
    InSequence sequence;
    STORAGE_NVRAM_HDMI_CEC_SETTINGS initial_settings = { (BOOLEAN)TRUE, (BOOLEAN)TRUE };
    HDMI_CEC_CONFIG initial_client_config = { (BOOLEAN)FALSE, (BOOLEAN)TRUE, (BOOLEAN)TRUE };
    HDMI_CEC_CONFIG fallback_client_config = { (BOOLEAN)FALSE, (BOOLEAN)TRUE, (BOOLEAN)FALSE };
    STORAGE_PERIODIC_REBOOT_INFO periodic_reboot_info = {
        PERIODIC_REBOOT_STATUS_ENABLED,
        PERIODIC_REBOOT_REASON_REGULAR,
        PERIODIC_REBOOT_STATUS_UNMUTE, 0, 0, 0
    };
    BOOLEAN cec_enabled = (BOOLEAN)FALSE;
    BOOLEAN one_touch_play_enabled = (BOOLEAN)FALSE;

    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        CLIENT_GetHdmiCecConfig(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(initial_client_config), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(periodic_reboot_info), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageGetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(initial_settings), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(HDMI_CEC_ENABLE, (BOOLEAN)TRUE))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(HDMI_CEC_ONE_TOUCH_ENABLE, (BOOLEAN)TRUE))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        CLIENT_GetHdmiCecConfig(_))
        .Times(1)
        .WillOnce(
            DoAll(SetArgPointee<0>(fallback_client_config), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(periodic_reboot_info), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageGetHDMICECSettings(_))
        .Times(1)
        .WillOnce(Return(ERROR));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(_))
        .Times(0);

    HDMI_CEC_Init();
    HDMI_CEC_Init();

    EXPECT_EQ(OK, ENGAPIHdmiCecIsEnabled(&cec_enabled));
    EXPECT_EQ((BOOLEAN)TRUE, cec_enabled);
    EXPECT_EQ(OK,
        ENGAPIHdmiCecIsOneTouchPlayEnabled(&one_touch_play_enabled));
    EXPECT_EQ((BOOLEAN)TRUE, one_touch_play_enabled);
}

/**
 * @Test Case Number: 3
 * @brief: Validate NULL pointer rejection for both CEC getter APIs.
 * @details: Both ENGAPIHdmiCecIsEnabled and ENGAPIHdmiCecIsOneTouchPlayEnabled
 *           should return ERROR when passed a NULL output pointer.
 * @param[in]    : None
 * @return       : ERROR
 **/
TEST_F(AppEngineHdmicecTest, ENGAPIHdmiCecGetters_NullPointerRejected_negative)
{
    EXPECT_EQ(ERROR, ENGAPIHdmiCecIsEnabled(NULL));
    EXPECT_EQ(ERROR, ENGAPIHdmiCecIsOneTouchPlayEnabled(NULL));
}

/**
 * @Test Case Number: 4
 * @brief: Validate both CEC getter APIs return values cached during Init.
 * @details: ENGAPIHdmiCecIsEnabled and ENGAPIHdmiCecIsOneTouchPlayEnabled
 *           should return the cec_enable and otp_enable values set by Init.
 * @param[in]    : None
 * @return       : OK
 **/
TEST_F(AppEngineHdmicecTest, ENGAPIHdmiCecGetters_ReturnCachedValues_positive)
{
    STORAGE_NVRAM_HDMI_CEC_SETTINGS nvram_settings = { (BOOLEAN)TRUE, (BOOLEAN)FALSE };
    HDMI_CEC_CONFIG client_config = { (BOOLEAN)FALSE, (BOOLEAN)FALSE, (BOOLEAN)FALSE };
    BOOLEAN cec_enabled = (BOOLEAN)TRUE;
    BOOLEAN one_touch_play_enabled = (BOOLEAN)FALSE;

    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageGetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(nvram_settings), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        CLIENT_GetHdmiCecConfig(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(client_config), Return(OK)));

    HDMI_CEC_Init();

    EXPECT_EQ(OK, ENGAPIHdmiCecIsEnabled(&cec_enabled));
    EXPECT_EQ((BOOLEAN)TRUE, cec_enabled);
    EXPECT_EQ(OK, ENGAPIHdmiCecIsOneTouchPlayEnabled(&one_touch_play_enabled));
    EXPECT_EQ((BOOLEAN)FALSE, one_touch_play_enabled);
}

/**
 * @Test Case Number: 5
 * @brief: Validate both CEC enable APIs when NVRAM get fails.
 * @details: ENGAPIHdmiCecEnable and ENGAPIHdmiCecOneTouchPlayEnable
 *           should both return ERROR and skip the NVRAM set call.
 * @param[in]    : TRUE
 * @return       : ERROR
 **/
TEST_F(AppEngineHdmicecTest, ENGAPIHdmiCecEnablers_GetSettingsFails_negative)
{
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageGetHDMICECSettings(_))
        .Times(2)
        .WillRepeatedly(Return(ERROR));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageSetHDMICECSettings(_))
        .Times(0);

    EXPECT_EQ(ERROR, ENGAPIHdmiCecEnable((BOOLEAN)TRUE));
    EXPECT_EQ(ERROR, ENGAPIHdmiCecOneTouchPlayEnable((BOOLEAN)TRUE));
}

/**
 * @Test Case Number: 6
 * @brief: Validate both CEC enable APIs when NVRAM set fails.
 * @details: ENGAPIHdmiCecEnable and ENGAPIHdmiCecOneTouchPlayEnable
 *           should both return ERROR and preserve the cached values.
 * @param[in]    : TRUE/FALSE
 * @return       : ERROR
 **/
TEST_F(AppEngineHdmicecTest, ENGAPIHdmiCecEnablers_SetSettingsFails_negative)
{
    STORAGE_NVRAM_HDMI_CEC_SETTINGS init_settings = { (BOOLEAN)FALSE, (BOOLEAN)TRUE };
    HDMI_CEC_CONFIG client_config = { (BOOLEAN)FALSE, (BOOLEAN)FALSE, (BOOLEAN)FALSE };
    BOOLEAN cec_enabled = (BOOLEAN)TRUE;
    BOOLEAN one_touch_play_enabled = (BOOLEAN)FALSE;

    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageGetHDMICECSettings(_))
        .Times(3)
        .WillOnce(DoAll(SetArgPointee<0>(init_settings), Return(OK)))
        .WillOnce(DoAll(SetArgPointee<0>(init_settings), Return(OK)))
        .WillOnce(DoAll(SetArgPointee<0>(init_settings), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        CLIENT_GetHdmiCecConfig(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(client_config), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageSetHDMICECSettings(_))
        .Times(2)
        .WillRepeatedly(Return(ERROR));

    HDMI_CEC_Init();

    EXPECT_EQ(ERROR, ENGAPIHdmiCecEnable((BOOLEAN)TRUE));
    EXPECT_EQ(OK, ENGAPIHdmiCecIsEnabled(&cec_enabled));
    EXPECT_EQ((BOOLEAN)FALSE, cec_enabled);

    EXPECT_EQ(ERROR, ENGAPIHdmiCecOneTouchPlayEnable((BOOLEAN)FALSE));
    EXPECT_EQ(OK, ENGAPIHdmiCecIsOneTouchPlayEnabled(&one_touch_play_enabled));
    EXPECT_EQ((BOOLEAN)TRUE, one_touch_play_enabled);
}

/**
 * @Test Case Number: 7
 * @brief: Validate both CEC enable APIs persist and update cache on success.
 * @details: ENGAPIHdmiCecEnable and ENGAPIHdmiCecOneTouchPlayEnable should
 *           write the correct field to NVRAM and update the module cache.
 * @param[in]    : TRUE (cec), FALSE (otp)
 * @return       : OK
 **/
TEST_F(AppEngineHdmicecTest,
    ENGAPIHdmiCecEnablers_UpdatesCacheOnSuccess_positive)
{
    STORAGE_NVRAM_HDMI_CEC_SETTINGS nvram_settings = { (BOOLEAN)FALSE, (BOOLEAN)TRUE };
    BOOLEAN cec_enabled = (BOOLEAN)FALSE;
    BOOLEAN one_touch_play_enabled = (BOOLEAN)TRUE;

    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageGetHDMICECSettings(_))
        .Times(2)
        .WillRepeatedly(DoAll(SetArgPointee<0>(nvram_settings), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageSetHDMICECSettings(
            Truly([](const STORAGE_NVRAM_HDMI_CEC_SETTINGS *settings) {
                return settings != NULL && settings->cec_enable == TRUE;
            })))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageSetHDMICECSettings(
            Truly([](const STORAGE_NVRAM_HDMI_CEC_SETTINGS *settings) {
                return settings != NULL
                    && settings->cec_one_touch_play_enable == FALSE;
            })))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(HDMI_CEC_ENABLE, _))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(HDMI_CEC_ONE_TOUCH_ENABLE, _))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(OK, ENGAPIHdmiCecEnable((BOOLEAN)TRUE));
    EXPECT_EQ(OK, ENGAPIHdmiCecIsEnabled(&cec_enabled));
    EXPECT_EQ((BOOLEAN)TRUE, cec_enabled);

    EXPECT_EQ(OK, ENGAPIHdmiCecOneTouchPlayEnable((BOOLEAN)FALSE));
    EXPECT_EQ(OK, ENGAPIHdmiCecIsOneTouchPlayEnabled(&one_touch_play_enabled));
    EXPECT_EQ((BOOLEAN)FALSE, one_touch_play_enabled);
}

/**
 * @Test Case Number: 8
 * @brief: Validate HDMI_CEC_Init calls APIHDMICECControl after successful NVRAM read.
 * @details: When storage read succeeds, HDMI_CEC_Init must call
 *           APIHDMICECControl(HDMI_CEC_ENABLE, cec_enable) with the loaded value.
 * @param[in]    : None
 * @return       : None
 **/
TEST_F(AppEngineHdmicecTest,
    HDMI_CEC_Init_CallsAPIHDMICECControl_positive)
{
    STORAGE_NVRAM_HDMI_CEC_SETTINGS nvram_settings = { (BOOLEAN)TRUE, (BOOLEAN)FALSE };
    HDMI_CEC_CONFIG client_config = { (BOOLEAN)FALSE, (BOOLEAN)TRUE, (BOOLEAN)FALSE };

    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageGetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(nvram_settings), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        CLIENT_GetHdmiCecConfig(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(client_config), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(HDMI_CEC_ENABLE, (BOOLEAN)TRUE))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(HDMI_CEC_ONE_TOUCH_ENABLE, (BOOLEAN)FALSE))
        .Times(1)
        .WillOnce(Return(OK));

    HDMI_CEC_Init();
}

/**
 * @Test Case Number: 9
 * @brief: Validate HDMI_CEC_Init skips APIHDMICECControl when storage read fails.
 * @details: When ENGAPIStorageGetHDMICECSettings returns ERROR, HDMI_CEC_Init
 *           must not call APIHDMICECControl.
 * @param[in]    : None
 * @return       : None
 **/
TEST_F(AppEngineHdmicecTest,
    HDMI_CEC_Init_APIHDMICECControl_StorageFailSkipsAPI_negative)
{
    HDMI_CEC_CONFIG client_config = { (BOOLEAN)FALSE, (BOOLEAN)TRUE, (BOOLEAN)FALSE };

    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageGetHDMICECSettings(_))
        .Times(1)
        .WillOnce(Return(ERROR));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        CLIENT_GetHdmiCecConfig(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(client_config), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(_, _))
        .Times(0);

    HDMI_CEC_Init();
}

/**
 * @Test Case Number: 10
 * @brief: Validate ENGAPIHdmiCecEnable calls APIHDMICECControl after successful NVRAM set.
 * @details: When both NVRAM get and set succeed, ENGAPIHdmiCecEnable must call
 *           APIHDMICECControl(HDMI_CEC_ENABLE, cec_enable) with the new value.
 * @param[in]    : cec_enable=FALSE
 * @return       : OK
 **/
TEST_F(AppEngineHdmicecTest,
    ENGAPIHdmiCecEnable_CallsAPIHDMICECControl_positive)
{
    STORAGE_NVRAM_HDMI_CEC_SETTINGS nvram_settings = { (BOOLEAN)TRUE, (BOOLEAN)FALSE };

    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageGetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(nvram_settings), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageSetHDMICECSettings(_))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(HDMI_CEC_ENABLE, (BOOLEAN)FALSE))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(OK, ENGAPIHdmiCecEnable((BOOLEAN)FALSE));
}

/**
 * @Test Case Number: 11
 * @brief: Validate ENGAPIHdmiCecEnable skips APIHDMICECControl when NVRAM set fails.
 * @details: When ENGAPIStorageSetHDMICECSettings returns ERROR, ENGAPIHdmiCecEnable
 *           must not call APIHDMICECControl.
 * @param[in]    : cec_enable=TRUE
 * @return       : ERROR
 **/
TEST_F(AppEngineHdmicecTest,
    ENGAPIHdmiCecEnable_APIHDMICECControl_NvramSetFail_SkipsAPI_negative)
{
    STORAGE_NVRAM_HDMI_CEC_SETTINGS nvram_settings = { (BOOLEAN)FALSE, (BOOLEAN)FALSE };

    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageGetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(nvram_settings), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageSetHDMICECSettings(_))
        .Times(1)
        .WillOnce(Return(ERROR));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(_, _))
        .Times(0);

    EXPECT_EQ(ERROR, ENGAPIHdmiCecEnable((BOOLEAN)TRUE));
}

/**
 * @Test Case Number: 12
 * @brief: Validate ENGAPIHdmiCecOneTouchPlayEnable calls APIHDMICECControl after
 *         successful NVRAM set.
 * @details: When both NVRAM get and set succeed,
 *           ENGAPIHdmiCecOneTouchPlayEnable must call
 *           APIHDMICECControl(HDMI_CEC_ONE_TOUCH_ENABLE, one_touch_play_enable)
 *           with the new value.
 * @param[in]    : one_touch_play_enable=TRUE
 * @return       : OK
 **/
TEST_F(AppEngineHdmicecTest,
    ENGAPIHdmiCecOneTouchPlayEnable_CallsAPIHDMICECControl_positive)
{
    STORAGE_NVRAM_HDMI_CEC_SETTINGS nvram_settings = { (BOOLEAN)TRUE, (BOOLEAN)FALSE };

    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageGetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(nvram_settings), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageSetHDMICECSettings(_))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(HDMI_CEC_ONE_TOUCH_ENABLE, (BOOLEAN)TRUE))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(OK, ENGAPIHdmiCecOneTouchPlayEnable((BOOLEAN)TRUE));
}

/**
 * @Test Case Number: 13
 * @brief: Validate ENGAPIHdmiCecOneTouchPlayEnable skips APIHDMICECControl when
 *         NVRAM set fails.
 * @details: When ENGAPIStorageSetHDMICECSettings returns ERROR,
 *           ENGAPIHdmiCecOneTouchPlayEnable must not call APIHDMICECControl.
 * @param[in]    : one_touch_play_enable=TRUE
 * @return       : ERROR
 **/
TEST_F(AppEngineHdmicecTest,
    ENGAPIHdmiCecOneTouchPlayEnable_APIHDMICECControl_NvramSetFail_SkipsAPI_negative)
{
    STORAGE_NVRAM_HDMI_CEC_SETTINGS nvram_settings = { (BOOLEAN)TRUE, (BOOLEAN)FALSE };

    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageGetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(nvram_settings), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageSetHDMICECSettings(_))
        .Times(1)
        .WillOnce(Return(ERROR));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(_, _))
        .Times(0);

    EXPECT_EQ(ERROR, ENGAPIHdmiCecOneTouchPlayEnable((BOOLEAN)TRUE));
}

/**
 * @Test Case Number: 14
 * @brief: Validate HDMI_CEC_Init restores NVRAM values to SHIM on passive standby
 *         wakeup, even when cec_on_bootup_enable is FALSE.
 * @details: When STORAGE_API_GetPeriodicRebootInfo returns
 *           PERIODIC_REBOOT_REASON_PASSIVE_STANDBY, HDMI_CEC_Init must sync
 *           NVRAM CEC preferences to SHIM regardless of cec_on_bootup_enable.
 *           It must also reset the reboot reason to PERIODIC_REBOOT_REASON_REGULAR
 *           via HDMI_CEC_UpdatePeriodicRebootReasonInNvram (only when the stored
 *           reason is PASSIVE_STANDBY). HDMI_CEC_UpdatePeriodicRebootReasonInNvram
 *           performs its own STORAGE_API_GetPeriodicRebootInfo read, so the mock
 *           must expect two calls.
 * @param[in]    : None
 * @return       : None
 **/
TEST_F(AppEngineHdmicecTest,
    HDMI_CEC_Init_ResetsPeriodicRebootReasonToRegular_ForPassiveStandby_positive)
{
    STORAGE_NVRAM_HDMI_CEC_SETTINGS nvram_settings = { (BOOLEAN)TRUE, (BOOLEAN)FALSE };
    HDMI_CEC_CONFIG client_config = { (BOOLEAN)FALSE, (BOOLEAN)FALSE, (BOOLEAN)FALSE };
    STORAGE_PERIODIC_REBOOT_INFO periodic_reboot_info = {
        PERIODIC_REBOOT_STATUS_DISABLED,
        PERIODIC_REBOOT_REASON_PASSIVE_STANDBY,
        PERIODIC_REBOOT_STATUS_UNMUTE, 15, 101, 999
    };

    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageGetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(nvram_settings), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        CLIENT_GetHdmiCecConfig(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(client_config), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(_))
        .Times(2)
        .WillRepeatedly(DoAll(SetArgPointee<0>(periodic_reboot_info), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(
            Truly([](const STORAGE_PERIODIC_REBOOT_INFO *info) {
                return info != NULL
                    && info->feature_status == 1
                    && info->reboot_reason == PERIODIC_REBOOT_REASON_REGULAR
                    && info->last_audio_output_level == 15
                    && info->last_tuned_channel == 101
                    && info->last_reboot_time == 999;
            })))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(HDMI_CEC_ENABLE, (BOOLEAN)TRUE))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(HDMI_CEC_ONE_TOUCH_ENABLE, (BOOLEAN)FALSE))
        .Times(1)
        .WillOnce(Return(OK));

    HDMI_CEC_Init();
}

/**
 * @Test Case Number: 15
 * @brief: Validate HDMI_CEC_Init suppresses CEC in SHIM when periodic reboot
 *         info read fails and cec_on_bootup_enable is FALSE.
 * @details: If STORAGE_API_GetPeriodicRebootInfo returns ERROR, reboot_reason
 *           defaults to PERIODIC_REBOOT_REASON_REGULAR. With
 *           cec_on_bootup_enable=FALSE and NORMAL_MODE startup,
 *           ShouldSuppressCecOnBoot returns TRUE and HDMI_CEC_Init suppresses
 *           CEC in SHIM. The periodic reboot info reset write is skipped since
 *           the default reason is not PASSIVE_STANDBY.
 * @param[in]    : None
 * @return       : None
 **/
TEST_F(AppEngineHdmicecTest,
    HDMI_CEC_Init_PeriodicRebootInfoReadFails_SkipsReset_negative)
{
    STORAGE_NVRAM_HDMI_CEC_SETTINGS nvram_settings = { (BOOLEAN)FALSE, (BOOLEAN)TRUE };
    HDMI_CEC_CONFIG client_config = { (BOOLEAN)FALSE, (BOOLEAN)FALSE, (BOOLEAN)FALSE };

    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageGetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(nvram_settings), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        CLIENT_GetHdmiCecConfig(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(client_config), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(_))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(HDMI_CEC_ENABLE, (BOOLEAN)FALSE))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(HDMI_CEC_ONE_TOUCH_ENABLE, (BOOLEAN)FALSE))
        .Times(1)
        .WillOnce(Return(OK));

    HDMI_CEC_Init();
}

/**
 * @Test Case Number: 16
 * @brief: Validate HDMI_CEC_Init still resets passive-standby reboot reason
 *         via HDMI_CEC_UpdatePeriodicRebootReasonInNvram when HDMI CEC
 *         settings read fails.
 * @details: Even if ENGAPIStorageGetHDMICECSettings fails, periodic reboot info
 *           should still be read and HDMI_CEC_UpdatePeriodicRebootReasonInNvram
 *           called with PERIODIC_REBOOT_REASON_REGULAR, which writes only when
 *           the current reason is passive standby. Because
 *           HDMI_CEC_UpdatePeriodicRebootReasonInNvram does its own
 *           STORAGE_API_GetPeriodicRebootInfo read, the mock must expect two calls.
 * @param[in]    : None
 * @return       : None
 **/
TEST_F(AppEngineHdmicecTest,
    HDMI_CEC_Init_HdmiSettingsReadFails_PassiveStandbyReasonStillReset_positive)
{
    HDMI_CEC_CONFIG client_config = { (BOOLEAN)FALSE, (BOOLEAN)FALSE, (BOOLEAN)FALSE };
    STORAGE_PERIODIC_REBOOT_INFO periodic_reboot_info = {
        PERIODIC_REBOOT_STATUS_ENABLED,
        PERIODIC_REBOOT_REASON_PASSIVE_STANDBY,
        PERIODIC_REBOOT_STATUS_UNMUTE, 10, 200, 888
    };

    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageGetHDMICECSettings(_))
        .Times(1)
        .WillOnce(Return(ERROR));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        CLIENT_GetHdmiCecConfig(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(client_config), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(_))
        .Times(2)
        .WillRepeatedly(DoAll(SetArgPointee<0>(periodic_reboot_info), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(
            Truly([](const STORAGE_PERIODIC_REBOOT_INFO *info) {
                return info != NULL
                    && info->reboot_reason == PERIODIC_REBOOT_REASON_REGULAR;
            })))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(_, _))
        .Times(0);

    HDMI_CEC_Init();
}

/**
 * @Test Case Number: 17
 * @brief: Validate HDMI_CEC_Init does not persist periodic reboot info for non-passive reasons.
 * @details: When reboot_reason is already PERIODIC_REBOOT_REASON_REGULAR, init
 *           must not call STORAGE_API_PutPeriodicRebootInfo.
 * @param[in]    : None
 * @return       : None
 **/
TEST_F(AppEngineHdmicecTest,
    HDMI_CEC_Init_NonPassiveRebootReason_DoesNotPersistReset_negative)
{
    STORAGE_NVRAM_HDMI_CEC_SETTINGS nvram_settings = { (BOOLEAN)TRUE, (BOOLEAN)TRUE };
    HDMI_CEC_CONFIG client_config = { (BOOLEAN)FALSE, (BOOLEAN)TRUE, (BOOLEAN)FALSE };
    STORAGE_PERIODIC_REBOOT_INFO periodic_reboot_info = {
        PERIODIC_REBOOT_STATUS_ENABLED,
        PERIODIC_REBOOT_REASON_REGULAR,
        PERIODIC_REBOOT_STATUS_UNMUTE, 12, 321, 777
    };

    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageGetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(nvram_settings), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        CLIENT_GetHdmiCecConfig(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(client_config), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(periodic_reboot_info), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(_))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(HDMI_CEC_ENABLE, (BOOLEAN)TRUE))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(HDMI_CEC_ONE_TOUCH_ENABLE, (BOOLEAN)TRUE))
        .Times(1)
        .WillOnce(Return(OK));

    HDMI_CEC_Init();
}

/**
 * @Test Case Number: 18
 * @brief: Validate periodic reboot reset path still executes when client
 *         config read fails.
 * @details: Even when CLIENT_GetHdmiCecConfig returns ERROR, HDMI_CEC_Init
 *           must still process periodic reboot info and reset the
 *           passive-standby reason to PERIODIC_REBOOT_REASON_REGULAR via
 *           HDMI_CEC_UpdatePeriodicRebootReasonInNvram when the stored reason is
 *           PERIODIC_REBOOT_REASON_PASSIVE_STANDBY. Because
 *           HDMI_CEC_UpdatePeriodicRebootReasonInNvram does its own
 *           STORAGE_API_GetPeriodicRebootInfo read, the mock must expect two calls.
 * @param[in]    : None
 * @return       : None
 **/
TEST_F(AppEngineHdmicecTest,
    HDMI_CEC_Init_ClientConfigReadFails_PeriodicPassiveResetStillPersisted_positive)
{
    STORAGE_NVRAM_HDMI_CEC_SETTINGS nvram_settings = { (BOOLEAN)TRUE, (BOOLEAN)FALSE };
    STORAGE_PERIODIC_REBOOT_INFO periodic_reboot_info = {
        PERIODIC_REBOOT_STATUS_ENABLED,
        PERIODIC_REBOOT_REASON_PASSIVE_STANDBY,
        PERIODIC_REBOOT_STATUS_UNMUTE, 11, 456, 1234
    };

    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageGetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(nvram_settings), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        CLIENT_GetHdmiCecConfig(_))
        .Times(1)
        .WillOnce(Return(ERROR));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(_))
        .Times(2)
        .WillRepeatedly(DoAll(SetArgPointee<0>(periodic_reboot_info), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(
            Truly([](const STORAGE_PERIODIC_REBOOT_INFO *info) {
                return info != NULL
                    && info->reboot_reason == PERIODIC_REBOOT_REASON_REGULAR
                    && info->last_audio_output_level == 11
                    && info->last_tuned_channel == 456
                    && info->last_reboot_time == 1234;
            })))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(HDMI_CEC_ENABLE, (BOOLEAN)TRUE))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(HDMI_CEC_ONE_TOUCH_ENABLE, (BOOLEAN)FALSE))
        .Times(1)
        .WillOnce(Return(OK));

    HDMI_CEC_Init();
}

/**
 * @Test Case Number: 19
 * @brief: Validate HDMI_CEC_Init suppresses CEC in SHIM when cec_on_bootup_enable
 *         is FALSE, reboot reason is regular, and startup mode is NORMAL_MODE.
 * @details: When CLIENT_GetHdmiCecConfig returns cec_on_bootup_enable=FALSE and
 *           STORAGE_API_GetPeriodicRebootInfo returns PERIODIC_REBOOT_REASON_REGULAR
 *           (not passive-standby), and APIGetStartupOperatingMode returns
 *           NORMAL_MODE, HDMI_CEC_Init must call
 *           APIHDMICECControl(HDMI_CEC_ENABLE, FALSE) and
 *           APIHDMICECControl(HDMI_CEC_ONE_TOUCH_ENABLE, FALSE) to suppress CEC
 *           in SHIM. No periodic reboot reason reset must occur.
 * @param[in]    : None
 * @return       : None
 **/
TEST_F(AppEngineHdmicecTest,
    HDMI_CEC_Init_CecOnBootupDisabled_RegularReboot_SuppressesCecInShim_positive)
{
    STORAGE_NVRAM_HDMI_CEC_SETTINGS nvram_settings = { (BOOLEAN)TRUE, (BOOLEAN)TRUE };
    HDMI_CEC_CONFIG client_config = { (BOOLEAN)FALSE, (BOOLEAN)FALSE, (BOOLEAN)FALSE };
    OPERATING_MODES startup_mode = NORMAL_MODE;
    STORAGE_PERIODIC_REBOOT_INFO periodic_reboot_info = {
        PERIODIC_REBOOT_STATUS_ENABLED,
        PERIODIC_REBOOT_REASON_REGULAR,
        PERIODIC_REBOOT_STATUS_UNMUTE, 0, 0, 0
    };

    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageGetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(nvram_settings), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        CLIENT_GetHdmiCecConfig(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(client_config), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(periodic_reboot_info), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_pmmMock>(),
        APIGetStartupOperatingMode(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(startup_mode), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(_))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(HDMI_CEC_ENABLE, (BOOLEAN)FALSE))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(HDMI_CEC_ONE_TOUCH_ENABLE, (BOOLEAN)FALSE))
        .Times(1)
        .WillOnce(Return(OK));

    HDMI_CEC_Init();
}

/**
 * @Test Case Number: 20
 * @brief: Validate HDMI_CEC_Init does not suppress CEC in SHIM when startup
 *         mode is STANDBY_MODE.
 * @details: With cec_on_bootup_enable=FALSE and non-passive reboot reason,
 *           suppression must be skipped when APIGetStartupOperatingMode returns
 *           STANDBY_MODE, and NVRAM preferences must be restored to SHIM.
 * @param[in]    : None
 * @return       : None
 **/
TEST_F(AppEngineHdmicecTest,
    HDMI_CEC_Init_CecOnBootupDisabled_RegularReboot_StandbyStartupMode_RestoresNvram_positive)
{
    STORAGE_NVRAM_HDMI_CEC_SETTINGS nvram_settings = { (BOOLEAN)TRUE, (BOOLEAN)TRUE };
    HDMI_CEC_CONFIG client_config = { (BOOLEAN)FALSE, (BOOLEAN)FALSE, (BOOLEAN)FALSE };
    OPERATING_MODES startup_mode = STANDBY_MODE;
    STORAGE_PERIODIC_REBOOT_INFO periodic_reboot_info = {
        PERIODIC_REBOOT_STATUS_ENABLED,
        PERIODIC_REBOOT_REASON_REGULAR,
        PERIODIC_REBOOT_STATUS_UNMUTE, 0, 0, 0
    };

    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageGetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(nvram_settings), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        CLIENT_GetHdmiCecConfig(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(client_config), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(periodic_reboot_info), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_pmmMock>(),
        APIGetStartupOperatingMode(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(startup_mode), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(_))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(HDMI_CEC_ENABLE, (BOOLEAN)TRUE))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(HDMI_CEC_ONE_TOUCH_ENABLE, (BOOLEAN)TRUE))
        .Times(1)
        .WillOnce(Return(OK));

    HDMI_CEC_Init();
}

/*****************************************************************************
 * Unit Test functions for HDMI_CEC_UpdatePeriodicRebootReasonInNvram with
 * PERIODIC_REBOOT_REASON_REGULAR (restore path)
 *
 * HDMI_CEC_UpdatePeriodicRebootReasonInNvram:
 *   Updates the periodic reboot reason in NVRAM. Reads current value and
 *   writes the new reason only when it differs from the stored value.
 *****************************************************************************/

/**
 * @Test Case Number: 21
 * @brief: Validate HDMI_CEC_UpdatePeriodicRebootReasonInNvram with
 *         PERIODIC_REBOOT_REASON_REGULAR writes REGULAR when current is
 *         PASSIVE_STANDBY.
 * @details: When STORAGE_API_GetPeriodicRebootInfo returns
 *           PERIODIC_REBOOT_REASON_PASSIVE_STANDBY, the function must call
 *           STORAGE_API_PutPeriodicRebootInfo with PERIODIC_REBOOT_REASON_REGULAR
 *           since the requested reason differs from the stored value.
 * @param[in]    : reboot_reason = PERIODIC_REBOOT_REASON_REGULAR
 * @return       : OK
 **/
TEST_F(AppEngineHdmicecTest,
    HDMI_CEC_UpdatePeriodicRebootReasonInNvram_WithRegular_PassiveStandby_WritesRegular_positive)
{
    STORAGE_PERIODIC_REBOOT_INFO periodic_reboot_info = {
        PERIODIC_REBOOT_STATUS_ENABLED,
        PERIODIC_REBOOT_REASON_PASSIVE_STANDBY,
        PERIODIC_REBOOT_STATUS_UNMUTE, 7, 300, 5000
    };

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(periodic_reboot_info), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(
            Truly([](const STORAGE_PERIODIC_REBOOT_INFO *info) {
                return info != NULL
                    && info->reboot_reason == PERIODIC_REBOOT_REASON_REGULAR
                    && info->last_audio_output_level == 7
                    && info->last_tuned_channel == 300
                    && info->last_reboot_time == 5000;
            })))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(OK,
        HDMI_CEC_UpdatePeriodicRebootReasonInNvram(
            PERIODIC_REBOOT_REASON_REGULAR));
}

/**
 * @Test Case Number: 22
 * @brief: Validate HDMI_CEC_UpdatePeriodicRebootReasonInNvram with
 *         PERIODIC_REBOOT_REASON_REGULAR skips write when current is already
 *         REGULAR (same value, no update needed).
 * @details: When reboot_reason is already PERIODIC_REBOOT_REASON_REGULAR,
 *           the requested value matches the stored value so
 *           STORAGE_API_PutPeriodicRebootInfo must not be called.
 * @param[in]    : reboot_reason = PERIODIC_REBOOT_REASON_REGULAR
 * @return       : OK
 **/
TEST_F(AppEngineHdmicecTest,
    HDMI_CEC_UpdatePeriodicRebootReasonInNvram_WithRegular_AlreadyRegular_SkipsPersist_negative)
{
    STORAGE_PERIODIC_REBOOT_INFO periodic_reboot_info = {
        PERIODIC_REBOOT_STATUS_ENABLED,
        PERIODIC_REBOOT_REASON_REGULAR,
        PERIODIC_REBOOT_STATUS_UNMUTE, 0, 0, 0
    };

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(periodic_reboot_info), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(_))
        .Times(0);

    EXPECT_EQ(OK,
        HDMI_CEC_UpdatePeriodicRebootReasonInNvram(
            PERIODIC_REBOOT_REASON_REGULAR));
}

/**
 * @Test Case Number: 23
 * @brief: Validate HDMI_CEC_UpdatePeriodicRebootReasonInNvram returns ERROR
 *         when STORAGE_API_GetPeriodicRebootInfo fails.
 * @details: When STORAGE_API_GetPeriodicRebootInfo returns ERROR,
 *           STORAGE_API_PutPeriodicRebootInfo must not be called and ERROR
 *           is returned.
 * @param[in]    : STORAGE_API_GetPeriodicRebootInfo returns ERROR
 * @return       : ERROR
 **/
TEST_F(AppEngineHdmicecTest,
    HDMI_CEC_UpdatePeriodicRebootReasonInNvram_ReadFails_ReturnsError_negative)
{
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(_))
        .Times(0);

    EXPECT_EQ(ERROR,
        HDMI_CEC_UpdatePeriodicRebootReasonInNvram(
            PERIODIC_REBOOT_REASON_REGULAR));
}

/*****************************************************************************
 * Unit Test functions for HDMI_CEC_UpdatePeriodicRebootReasonInNvram with
 * PERIODIC_REBOOT_REASON_PASSIVE_STANDBY (store path)
 *
 * HDMI_CEC_UpdatePeriodicRebootReasonInNvram:
 *   Updates the periodic reboot reason in NVRAM. Reads current value and
 *   writes the new reason only when it differs from the stored value.
 *****************************************************************************/

/**
 * @Test Case Number: 24
 * @brief: Validate HDMI_CEC_UpdatePeriodicRebootReasonInNvram with
 *         PERIODIC_REBOOT_REASON_PASSIVE_STANDBY persists the reason when
 *         current is REGULAR.
 * @details: When STORAGE_API_GetPeriodicRebootInfo returns
 *           PERIODIC_REBOOT_REASON_REGULAR, the requested reason differs from
 *           the stored value so STORAGE_API_PutPeriodicRebootInfo must be
 *           called with PERIODIC_REBOOT_REASON_PASSIVE_STANDBY.
 * @param[in]    : reboot_reason = PERIODIC_REBOOT_REASON_PASSIVE_STANDBY
 * @return       : OK
 **/
TEST_F(AppEngineHdmicecTest,
    HDMI_CEC_UpdatePeriodicRebootReasonInNvram_WithPassiveStandby_RegularCurrent_PersistsPassiveStandby_positive)
{
    STORAGE_PERIODIC_REBOOT_INFO periodic_reboot_info = {
        PERIODIC_REBOOT_STATUS_ENABLED,
        PERIODIC_REBOOT_REASON_REGULAR,
        PERIODIC_REBOOT_STATUS_UNMUTE, 5, 100, 2000
    };

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(periodic_reboot_info), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(
            Truly([](const STORAGE_PERIODIC_REBOOT_INFO *info) {
                return info != NULL
                    && info->reboot_reason
                        == PERIODIC_REBOOT_REASON_PASSIVE_STANDBY
                    && info->last_audio_output_level == 5
                    && info->last_tuned_channel == 100
                    && info->last_reboot_time == 2000;
            })))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(OK,
        HDMI_CEC_UpdatePeriodicRebootReasonInNvram(
            PERIODIC_REBOOT_REASON_PASSIVE_STANDBY));
}

/**
 * @Test Case Number: 25
 * @brief: Validate HDMI_CEC_UpdatePeriodicRebootReasonInNvram returns ERROR
 *         when STORAGE_API_GetPeriodicRebootInfo fails.
 * @details: When STORAGE_API_GetPeriodicRebootInfo returns ERROR,
 *           STORAGE_API_PutPeriodicRebootInfo must not be called and
 *           ERROR is returned.
 * @param[in]    : STORAGE_API_GetPeriodicRebootInfo returns ERROR
 * @return       : ERROR
 **/
TEST_F(AppEngineHdmicecTest,
    HDMI_CEC_UpdatePeriodicRebootReasonInNvram_WithPassiveStandby_GetFails_ReturnsError_negative)
{
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(_))
        .Times(0);

    EXPECT_EQ(ERROR,
        HDMI_CEC_UpdatePeriodicRebootReasonInNvram(
            PERIODIC_REBOOT_REASON_PASSIVE_STANDBY));
}

/**
 * @Test Case Number: 26
 * @brief: Validate HDMI_CEC_UpdatePeriodicRebootReasonInNvram returns ERROR
 *         when STORAGE_API_PutPeriodicRebootInfo fails.
 * @details: When STORAGE_API_GetPeriodicRebootInfo returns OK with
 *           PERIODIC_REBOOT_REASON_REGULAR (differs from requested
 *           PASSIVE_STANDBY so write is triggered) but
 *           STORAGE_API_PutPeriodicRebootInfo returns ERROR, the function
 *           must return ERROR.
 * @param[in]    : STORAGE_API_PutPeriodicRebootInfo returns ERROR
 * @return       : ERROR
 **/
TEST_F(AppEngineHdmicecTest,
    HDMI_CEC_UpdatePeriodicRebootReasonInNvram_WithPassiveStandby_PutFails_ReturnsError_negative)
{
    STORAGE_PERIODIC_REBOOT_INFO periodic_reboot_info = {
        PERIODIC_REBOOT_STATUS_ENABLED,
        PERIODIC_REBOOT_REASON_REGULAR,
        PERIODIC_REBOOT_STATUS_UNMUTE, 0, 0, 0
    };

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(periodic_reboot_info), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_EQ(ERROR,
        HDMI_CEC_UpdatePeriodicRebootReasonInNvram(
            PERIODIC_REBOOT_REASON_PASSIVE_STANDBY));
}

/**
 * @Test Case Number: 27
 * @brief: Validate HDMI_CEC_UpdatePeriodicRebootReasonInNvram with
 *         PERIODIC_REBOOT_REASON_PASSIVE_STANDBY skips write when current is
 *         already PASSIVE_STANDBY.
 * @details: When the stored reboot_reason is already
 *           PERIODIC_REBOOT_REASON_PASSIVE_STANDBY, the requested value
 *           matches the stored value so STORAGE_API_PutPeriodicRebootInfo
 *           must not be called and OK is returned.
 * @param[in]    : reboot_reason = PERIODIC_REBOOT_REASON_PASSIVE_STANDBY
 * @return       : OK
 **/
TEST_F(AppEngineHdmicecTest,
    HDMI_CEC_UpdatePeriodicRebootReasonInNvram_WithPassiveStandby_AlreadyPassiveStandby_SkipsPersist_negative)
{
    STORAGE_PERIODIC_REBOOT_INFO periodic_reboot_info = {
        PERIODIC_REBOOT_STATUS_ENABLED,
        PERIODIC_REBOOT_REASON_PASSIVE_STANDBY,
        PERIODIC_REBOOT_STATUS_UNMUTE, 0, 0, 0
    };

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(periodic_reboot_info), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(_))
        .Times(0);

    EXPECT_EQ(OK,
        HDMI_CEC_UpdatePeriodicRebootReasonInNvram(
            PERIODIC_REBOOT_REASON_PASSIVE_STANDBY));
}
