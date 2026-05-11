/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */

#include "hdmicecMock.h"

using ::testing::_;
using ::testing::DoAll;
using ::testing::InSequence;
using ::testing::Return;
using ::testing::SetArgPointee;
using ::testing::Truly;

namespace {

class AppEngineHdmicecMocks
    : public ::testing::NiceMock<AppEngine_hdmicecMock>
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
    STORAGE_NVRAM_HDMI_CEC_SETTINGS nvram_settings = { TRUE, FALSE };
    HDMI_CEC_CONFIG client_config = { FALSE, TRUE, FALSE };
    BOOLEAN cec_enabled = FALSE;
    BOOLEAN one_touch_play_enabled = TRUE;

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
    EXPECT_EQ(TRUE, cec_enabled);
    EXPECT_EQ(OK,
        ENGAPIHdmiCecIsOneTouchPlayEnabled(&one_touch_play_enabled));
    EXPECT_EQ(FALSE, one_touch_play_enabled);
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
    STORAGE_NVRAM_HDMI_CEC_SETTINGS initial_settings = { TRUE, TRUE };
    HDMI_CEC_CONFIG initial_client_config = { FALSE, FALSE, TRUE };
    HDMI_CEC_CONFIG fallback_client_config = { FALSE, TRUE, FALSE };
    BOOLEAN cec_enabled = FALSE;
    BOOLEAN one_touch_play_enabled = FALSE;

    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageGetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(initial_settings), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        CLIENT_GetHdmiCecConfig(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(initial_client_config), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageGetHDMICECSettings(_))
        .Times(1)
        .WillOnce(Return(ERROR));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        CLIENT_GetHdmiCecConfig(_))
        .Times(1)
        .WillOnce(
            DoAll(SetArgPointee<0>(fallback_client_config), Return(OK)));

    HDMI_CEC_Init();
    HDMI_CEC_Init();

    EXPECT_EQ(OK, ENGAPIHdmiCecIsEnabled(&cec_enabled));
    EXPECT_EQ(TRUE, cec_enabled);
    EXPECT_EQ(OK,
        ENGAPIHdmiCecIsOneTouchPlayEnabled(&one_touch_play_enabled));
    EXPECT_EQ(TRUE, one_touch_play_enabled);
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
    STORAGE_NVRAM_HDMI_CEC_SETTINGS nvram_settings = { FALSE, TRUE };
    HDMI_CEC_CONFIG client_config = { FALSE, FALSE, FALSE };
    BOOLEAN cec_enabled = TRUE;
    BOOLEAN one_touch_play_enabled = FALSE;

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
    EXPECT_EQ(FALSE, cec_enabled);
    EXPECT_EQ(OK, ENGAPIHdmiCecIsOneTouchPlayEnabled(&one_touch_play_enabled));
    EXPECT_EQ(TRUE, one_touch_play_enabled);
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

    EXPECT_EQ(ERROR, ENGAPIHdmiCecEnable(TRUE));
    EXPECT_EQ(ERROR, ENGAPIHdmiCecOneTouchPlayEnable(TRUE));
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
    STORAGE_NVRAM_HDMI_CEC_SETTINGS init_settings = { FALSE, TRUE };
    HDMI_CEC_CONFIG client_config = { FALSE, FALSE, FALSE };
    BOOLEAN cec_enabled = TRUE;
    BOOLEAN one_touch_play_enabled = FALSE;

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

    EXPECT_EQ(ERROR, ENGAPIHdmiCecEnable(TRUE));
    EXPECT_EQ(OK, ENGAPIHdmiCecIsEnabled(&cec_enabled));
    EXPECT_EQ(FALSE, cec_enabled);

    EXPECT_EQ(ERROR, ENGAPIHdmiCecOneTouchPlayEnable(FALSE));
    EXPECT_EQ(OK, ENGAPIHdmiCecIsOneTouchPlayEnabled(&one_touch_play_enabled));
    EXPECT_EQ(TRUE, one_touch_play_enabled);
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
    STORAGE_NVRAM_HDMI_CEC_SETTINGS nvram_settings = { FALSE, TRUE };
    BOOLEAN cec_enabled = FALSE;
    BOOLEAN one_touch_play_enabled = TRUE;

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

    EXPECT_EQ(OK, ENGAPIHdmiCecEnable(TRUE));
    EXPECT_EQ(OK, ENGAPIHdmiCecIsEnabled(&cec_enabled));
    EXPECT_EQ(TRUE, cec_enabled);

    EXPECT_EQ(OK, ENGAPIHdmiCecOneTouchPlayEnable(FALSE));
    EXPECT_EQ(OK, ENGAPIHdmiCecIsOneTouchPlayEnabled(&one_touch_play_enabled));
    EXPECT_EQ(FALSE, one_touch_play_enabled);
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
    STORAGE_NVRAM_HDMI_CEC_SETTINGS nvram_settings = { TRUE, FALSE };
    HDMI_CEC_CONFIG client_config = { FALSE, TRUE, FALSE };

    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageGetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(nvram_settings), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        CLIENT_GetHdmiCecConfig(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(client_config), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(HDMI_CEC_ENABLE, TRUE))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(HDMI_CEC_ONE_TOUCH_ENABLE, FALSE))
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
    HDMI_CEC_CONFIG client_config = { FALSE, TRUE, FALSE };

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
    STORAGE_NVRAM_HDMI_CEC_SETTINGS nvram_settings = { TRUE, FALSE };

    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageGetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(nvram_settings), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageSetHDMICECSettings(_))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(HDMI_CEC_ENABLE, FALSE))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(OK, ENGAPIHdmiCecEnable(FALSE));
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
    STORAGE_NVRAM_HDMI_CEC_SETTINGS nvram_settings = { FALSE, FALSE };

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

    EXPECT_EQ(ERROR, ENGAPIHdmiCecEnable(TRUE));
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
    STORAGE_NVRAM_HDMI_CEC_SETTINGS nvram_settings = { FALSE, FALSE };

    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageGetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(nvram_settings), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        ENGAPIStorageSetHDMICECSettings(_))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_hdmicecMock>(),
        APIHDMICECControl(HDMI_CEC_ONE_TOUCH_ENABLE, TRUE))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(OK, ENGAPIHdmiCecOneTouchPlayEnable(TRUE));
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
    STORAGE_NVRAM_HDMI_CEC_SETTINGS nvram_settings = { FALSE, FALSE };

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

    EXPECT_EQ(ERROR, ENGAPIHdmiCecOneTouchPlayEnable(TRUE));
}
