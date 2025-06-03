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
 * natsiTest.cpp
 * ============================
 *
 * @Author -Sheetalkumar Surapur
 * @Created date - 07-04-2025
 *
 * @brief This file contains the Test case implementation for \epgengine\Native\code\com\nds\epg\si\natsi.c file.
  it has UNIT test cases for NATSI_natGetSITableLoadStatus function.
 */

#include <gtest/gtest.h>
#include <regex>
#include "natsiMock.h"

namespace {

class NatsiMock
    : public ::testing::NiceMock<epgEngine_natsiMock>
{
};
}
class Epgengine_natsiTest : public EvoBaseFixture<NatsiMock>
{
    public:
       void SetUp(){}
       void TearDown(){}
};
/**************************************************************************************************
* Unit Test functions for natsi.c of si in epgengine evolution middleware component.
* natsi :
*           The file acts as a bridge between the Java-based EPG application and the native SI engine,
*           enabling efficient management of SI data and seamless communication between the two layers.
*
*           @return Whether the request succeeded or failed to the caller.
**************************************************************************************************/

/**
 * @Test Case Number: 1
 * @brief : NATSI_natGetSITableLoadStatus function validation.
 *          Test when ENGAPIDvbSimGetSITableLoadStatus returns OK and the table is loaded.
 * @param[in]    : NatEnv, jclass, jint
 * @return       : JNI_TRUE
 */
TEST_F(Epgengine_natsiTest, NATSI_natGetSITableLoadStatus_TableLoadedTestPositive) {
    _SITableID siTableId = static_cast<_SITableID>(1);
    BOOLEAN loaded = TRUE;

    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(),
         ENGAPIDvbSimGetSITableLoadStatus(siTableId, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(loaded), Return(OK)));

    EXPECT_EQ(JNI_TRUE, NATSI_natGetSITableLoadStatus(nullptr, (jclass)nullptr, siTableId));
}

/**
 * @Test Case Number: 2
 * @brief : NATSI_natGetSITableLoadStatus function validation.
 *          Test when ENGAPIDvbSimGetSITableLoadStatus returns OK and the table is not loaded.
 * @param[in]    : NatEnv, jclass, jint
 * @return       : JNI_FALSE
 */
TEST_F(Epgengine_natsiTest, NATSI_natGetSITableLoadStatus_TableNotLoadedTestNegative) {
    _SITableID siTableId = static_cast<_SITableID>(2);
    BOOLEAN loaded = FALSE;

    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(),
         ENGAPIDvbSimGetSITableLoadStatus(siTableId, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(loaded), Return(OK)));

    EXPECT_EQ(JNI_FALSE, NATSI_natGetSITableLoadStatus(nullptr, (jclass)nullptr, siTableId));
}

/**
 * @Test Case Number: 3
 * @brief : NATSI_natGetSITableLoadStatus function validation.
 *          Test when ENGAPIDvbSimGetSITableLoadStatus returns ERROR.
 * @param[in]    : NatEnv, jclass, jint
 * @return       : JNI_ERROR
 */
TEST_F(Epgengine_natsiTest, NATSI_natGetSITableLoadStatus_ErrorTestNegative) {
    _SITableID siTableId = static_cast<_SITableID>(3);

    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(),
         ENGAPIDvbSimGetSITableLoadStatus(siTableId, testing::_))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_EQ(JNI_ERROR, NATSI_natGetSITableLoadStatus(nullptr, (jclass)nullptr, siTableId));
}

/**
 * @Test Case Number: 4
 * @brief : NATSI_natGetSITableLoadStatus function validation.
 *          Test when ENGAPIDvbSimGetSITableLoadStatus is not called due to 'jSiTableId' invalid input.
 * @param[in]    : NatEnv, jclass, jint
 * @return       : JNI_ERROR
 */
TEST_F(Epgengine_natsiTest, NATSI_natGetSITableLoadStatus_InvalidInputTestNegative) {
    jint jSiTableId = -1;

    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(),
         ENGAPIDvbSimGetSITableLoadStatus(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(NOT_OK));

    EXPECT_EQ(JNI_ERROR, NATSI_natGetSITableLoadStatus(nullptr, (jclass)nullptr, jSiTableId));
}

/**
 * @Test Case Number: 5
 * @brief : NATSI_natGetSITableLoadStatus function validation.
 *          Test when ENGAPIDvbSimGetSITableLoadStatus  is called even in null JNI environment.
 * @param[in]    : NatEnv, jclass, jint
 * @return       : JNI_FALSE
 */
TEST_F(Epgengine_natsiTest, NATSI_natGetSITableLoadStatus_NullJNIEnvTestNegative) {
    _SITableID siTableId = static_cast<_SITableID>(5);

    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(),
         ENGAPIDvbSimGetSITableLoadStatus(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(JNI_FALSE, NATSI_natGetSITableLoadStatus(nullptr, (jclass)nullptr, siTableId));
}

/**
 * @Test Case Number: 6
 * @brief : NATSI_natGetSITableLoadStatus function validation.
 *          Test when ENGAPIDvbSimGetSITableLoadStatus is not called due to null siTableId.
 * @param[in]    : NatEnv, jclass, jint
 * @return       : JNI_ERROR
 */
TEST_F(Epgengine_natsiTest, NATSI_natGetSITableLoadStatus_NullSiTableIdTestNegative) {
    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(),
         ENGAPIDvbSimGetSITableLoadStatus(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(NOT_OK));

    EXPECT_EQ(JNI_ERROR, NATSI_natGetSITableLoadStatus(nullptr, (jclass)nullptr, (jint)nullptr));
}

/**
 * @Test Case Number: 7
 * @brief : NATSI_natGetSITableLoadStatus function validation.
 *          Test when ENGAPIDvbSimGetSITableLoadStatus is not called due to a large siTableId (maximum value).
 * @param[in]    : NatEnv, jclass, jint 
 * @return       : JNI_ERROR
 */
TEST_F(Epgengine_natsiTest, NATSI_natGetSITableLoadStatus_LargeSiTableIdTestNegative) {
    _SITableID siTableId = static_cast<_SITableID>(std::numeric_limits<_SITableID>::max());

    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(),
         ENGAPIDvbSimGetSITableLoadStatus(siTableId, testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    EXPECT_EQ(JNI_ERROR, NATSI_natGetSITableLoadStatus(nullptr, (jclass)nullptr, siTableId));
}

/**
 * @Test Case Number: 8
 * @brief : NATSI_natGetSITableLoadStatus function validation.
 *          Test when multiple calls are made to NATSI_natGetSITableLoadStatus with different siTableId IDs.
 * @param[in]    : NatEnv, jclass, jint
 * @return       : JNI_TRUE/JNI_FALSE based on the mocked behavior.
 */
TEST_F(Epgengine_natsiTest, NATSI_natGetSITableLoadStatus_MultipleCallsTestNegative) {
    _SITableID siTableId1 = static_cast<_SITableID>(10);
    _SITableID siTableId2 = static_cast<_SITableID>(11);
    BOOLEAN loaded = TRUE;
    BOOLEAN notLoaded = FALSE;

    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(),
         ENGAPIDvbSimGetSITableLoadStatus(siTableId1, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(loaded), testing::Return(OK)));

    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(),
         ENGAPIDvbSimGetSITableLoadStatus(siTableId2, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(notLoaded), testing::Return(OK)));

    EXPECT_EQ(JNI_TRUE, NATSI_natGetSITableLoadStatus(nullptr, (jclass)nullptr, siTableId1));
    EXPECT_EQ(JNI_FALSE, NATSI_natGetSITableLoadStatus(nullptr, (jclass)nullptr, siTableId2));
}
