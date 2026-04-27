/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */

#include "nathdmicecMock.h"

using ::testing::_;
using ::testing::DoAll;
using ::testing::Return;
using ::testing::SetArgPointee;

namespace {

class NATHdmicecMock
    : public ::testing::NiceMock<epgEngine_nathdmicecMock>
{
};

} /* namespace */

class Epgengine_nathdmicecTest : public EvoBaseFixture<NATHdmicecMock>
{
public:
    void SetUp() override {}
    void TearDown() override {}
};

/**
 * @Test Case Number: 1
 * @brief: Validate nativeIsEnabled and nativeIsOneTouchPlayEnabled return JNI_TRUE.
 * @details: Both getter JNI bridges map an enabled ENGAPI state to JNI_TRUE.
 * @param[in]    : NatEnv, jclass
 * @return       : JNI_TRUE
 **/
TEST_F(Epgengine_nathdmicecTest,
    NATHDMICEC_nativeIsGetters_JniTrueWhenEnabled_positive)
{
    EXPECT_CALL(GetInstance<epgEngine_nathdmicecMock>(),
        ENGAPIHdmiCecIsEnabled(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(TRUE), Return(OK)));
    EXPECT_EQ(JNI_TRUE,
        Java_com_nds_core_epg_hdmicec_HdmiCecImpl_nativeIsEnabled(
            reinterpret_cast<NatEnv*>(0x1), 0));

    EXPECT_CALL(GetInstance<epgEngine_nathdmicecMock>(),
        ENGAPIHdmiCecIsOneTouchPlayEnabled(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(TRUE), Return(OK)));
    EXPECT_EQ(JNI_TRUE,
        Java_com_nds_core_epg_hdmicec_HdmiCecImpl_nativeIsOneTouchPlayEnabled(
            reinterpret_cast<NatEnv*>(0x2), 0));
}

/**
 * @Test Case Number: 2
 * @brief: Validate nativeIsEnabled and nativeIsOneTouchPlayEnabled return JNI_FALSE.
 * @details: Both getter JNI bridges map a disabled ENGAPI state to JNI_FALSE.
 * @param[in]    : NatEnv, jclass
 * @return       : JNI_FALSE
 **/
TEST_F(Epgengine_nathdmicecTest,
    NATHDMICEC_nativeIsGetters_JniFalseWhenDisabled_positive)
{
    EXPECT_CALL(GetInstance<epgEngine_nathdmicecMock>(),
        ENGAPIHdmiCecIsEnabled(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(FALSE), Return(OK)));
    EXPECT_EQ(JNI_FALSE,
        Java_com_nds_core_epg_hdmicec_HdmiCecImpl_nativeIsEnabled(
            reinterpret_cast<NatEnv*>(0x3), 0));

    EXPECT_CALL(GetInstance<epgEngine_nathdmicecMock>(),
        ENGAPIHdmiCecIsOneTouchPlayEnabled(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(FALSE), Return(OK)));
    EXPECT_EQ(JNI_FALSE,
        Java_com_nds_core_epg_hdmicec_HdmiCecImpl_nativeIsOneTouchPlayEnabled(
            reinterpret_cast<NatEnv*>(0x4), 0));
}

/**
 * @Test Case Number: 3
 * @brief: Validate nativeIsEnabled and nativeIsOneTouchPlayEnabled return JNI_ERROR.
 * @details: Both getter JNI bridges propagate JNI_ERROR when the ENGAPI call fails.
 * @param[in]    : NatEnv, jclass
 * @return       : JNI_ERROR
 **/
TEST_F(Epgengine_nathdmicecTest,
    NATHDMICEC_nativeIsGetters_JniErrorOnApiFailure_negative)
{
    EXPECT_CALL(GetInstance<epgEngine_nathdmicecMock>(),
        ENGAPIHdmiCecIsEnabled(_))
        .Times(1)
        .WillOnce(Return(ERROR));
    EXPECT_EQ(JNI_ERROR,
        Java_com_nds_core_epg_hdmicec_HdmiCecImpl_nativeIsEnabled(
            reinterpret_cast<NatEnv*>(0x5), 0));

    EXPECT_CALL(GetInstance<epgEngine_nathdmicecMock>(),
        ENGAPIHdmiCecIsOneTouchPlayEnabled(_))
        .Times(1)
        .WillOnce(Return(ERROR));
    EXPECT_EQ(JNI_ERROR,
        Java_com_nds_core_epg_hdmicec_HdmiCecImpl_nativeIsOneTouchPlayEnabled(
            reinterpret_cast<NatEnv*>(0x6), 0));
}

/**
 * @Test Case Number: 4
 * @brief: Validate nativeSetEnabled and nativeSetOneTouchPlayEnabled map JNI_TRUE to TRUE.
 * @details: Both setter JNI bridges convert JNI_TRUE to TRUE before calling ENGAPI.
 * @param[in]    : NatEnv, jclass, JNI_TRUE
 * @return       : JNI_OK
 **/
TEST_F(Epgengine_nathdmicecTest,
    NATHDMICEC_nativeSetters_JniTrueMapsToTrue_positive)
{
    EXPECT_CALL(GetInstance<epgEngine_nathdmicecMock>(),
        ENGAPIHdmiCecEnable(TRUE))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_EQ(JNI_OK,
        Java_com_nds_core_epg_hdmicec_HdmiCecImpl_nativeSetEnabled(
            reinterpret_cast<NatEnv*>(0x7), 0, JNI_TRUE));

    EXPECT_CALL(GetInstance<epgEngine_nathdmicecMock>(),
        ENGAPIHdmiCecOneTouchPlayEnable(TRUE))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_EQ(JNI_OK,
        Java_com_nds_core_epg_hdmicec_HdmiCecImpl_nativeSetOneTouchPlayEnabled(
            reinterpret_cast<NatEnv*>(0x8), 0, JNI_TRUE));
}

/**
 * @Test Case Number: 5
 * @brief: Validate nativeSetEnabled and nativeSetOneTouchPlayEnabled map non-true to FALSE.
 * @details: Both setter JNI bridges convert JNI_FALSE to FALSE before calling ENGAPI.
 * @param[in]    : NatEnv, jclass, JNI_FALSE
 * @return       : JNI_OK
 **/
TEST_F(Epgengine_nathdmicecTest,
    NATHDMICEC_nativeSetters_NonTrueMapsToFalse_positive)
{
    EXPECT_CALL(GetInstance<epgEngine_nathdmicecMock>(),
        ENGAPIHdmiCecEnable(FALSE))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_EQ(JNI_OK,
        Java_com_nds_core_epg_hdmicec_HdmiCecImpl_nativeSetEnabled(
            reinterpret_cast<NatEnv*>(0x9), 0, JNI_FALSE));

    EXPECT_CALL(GetInstance<epgEngine_nathdmicecMock>(),
        ENGAPIHdmiCecOneTouchPlayEnable(FALSE))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_EQ(JNI_OK,
        Java_com_nds_core_epg_hdmicec_HdmiCecImpl_nativeSetOneTouchPlayEnabled(
            reinterpret_cast<NatEnv*>(0xa), 0, JNI_FALSE));
}

/**
 * @Test Case Number: 6
 * @brief: Validate nativeSetEnabled and nativeSetOneTouchPlayEnabled return JNI_ERROR.
 * @details: Both setter JNI bridges propagate JNI_ERROR when the ENGAPI call fails.
 * @param[in]    : NatEnv, jclass, JNI_TRUE
 * @return       : JNI_ERROR
 **/
TEST_F(Epgengine_nathdmicecTest,
    NATHDMICEC_nativeSetters_JniErrorOnApiFailure_negative)
{
    EXPECT_CALL(GetInstance<epgEngine_nathdmicecMock>(),
        ENGAPIHdmiCecEnable(TRUE))
        .Times(1)
        .WillOnce(Return(ERROR));
    EXPECT_EQ(JNI_ERROR,
        Java_com_nds_core_epg_hdmicec_HdmiCecImpl_nativeSetEnabled(
            reinterpret_cast<NatEnv*>(0xb), 0, JNI_TRUE));

    EXPECT_CALL(GetInstance<epgEngine_nathdmicecMock>(),
        ENGAPIHdmiCecOneTouchPlayEnable(TRUE))
        .Times(1)
        .WillOnce(Return(ERROR));
    EXPECT_EQ(JNI_ERROR,
        Java_com_nds_core_epg_hdmicec_HdmiCecImpl_nativeSetOneTouchPlayEnabled(
            reinterpret_cast<NatEnv*>(0xc), 0, JNI_TRUE));
}
