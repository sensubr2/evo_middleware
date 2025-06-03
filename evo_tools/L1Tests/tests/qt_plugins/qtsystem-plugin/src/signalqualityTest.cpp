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
 * @file signalqualityTest.cpp
 * @brief This file contains the Test case implementation for qt_plugins/qtsystem-plugin/src/signalquality.cpp file.
 *        It has UNIT test cases for getFrontEndSignalInfo.
 * @author [Rohan Alli]
 * @date [30-04-2025]
 */
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "qtsystem_pluginMock.h"

#define TEST_TUNER_LOCKED          (0x1)
#define TEST_TUNER_NOT_LOCKED      (0x0)
#define TEST_SIGNAL_STRENGTH       (128)
#define TEST_SIGNAL_MARGIN         (64)
#define TEST_CNR                   (100)
#define TEST_SIGNAL_STRENGTH_ZERO  (0)
#define TEST_SIGNAL_MARGIN_ZERO    (0)
#define TEST_CNR_ZERO              (0)
#define TEST_SIGNAL_STRENGTH_MAX   (0xFF)
#define TEST_SIGNAL_MARGIN_MAX     (0xFF)
#define TEST_CNR_MAX               (0xFFFF)


// Added macros for expected values in assertions
#define EXPECTED_TUNER_LOCKED       (true)
#define EXPECTED_TUNER_NOT_LOCKED   (false)
#define EXPECTED_SIGNAL_STRENGTH    (50)
#define EXPECTED_SIGNAL_LEVEL       (128)
#define EXPECTED_SIGNAL_QUALITY     (25)
#define EXPECTED_CNR                (100)
// Added macro for expected size
#define EXPECTED_SIGNAL_INFO_SIZE      (5)
#define EXPECTED_SIGNAL_STRENGTH_ZERO  (0)
#define EXPECTED_SIGNAL_MARGIN_ZERO    (0)
#define EXPECTED_CNR_ZERO              (0)
#define EXPECTED_SIGNAL_LEVEL_ZERO     (0)
#define EXPECTED_SIGNAL_QUALITY_ZERO   (0)

#define EXPECTED_TUNER_LOCKED_MAX      (255)
#define EXPECTED_SIGNAL_STRENGTH_MAX   (100)
#define EXPECTED_SIGNAL_LEVEL_MAX      (255)
#define EXPECTED_SIGNAL_QUALITY_MAX    (100)
#define EXPECTED_CNR_MAX               (65535)

using namespace ::testing;
using namespace stbsystem;


class Qt_PluginsSignalQualityMocks : public ::testing::NiceMock<Qt_PluginsSystemPlatformApiMock>
{
public:
    Qt_PluginsSignalQualityMocks() {}
    ~Qt_PluginsSignalQualityMocks() {}
};

class Qt_PluginsSignalQualityTest : public EvoBaseFixture<Qt_PluginsSignalQualityMocks>
{
public:
    Qt_PluginsSignalQualityTest() : m_pSignalQuality(new SignalQuality()) {}
    ~Qt_PluginsSignalQualityTest() { delete m_pSignalQuality; }
    void SetUp(){}
    void TearDown(){}

protected:
    SignalQuality *m_pSignalQuality;
};

/**************************************************************************************************
* Unit Test functions for getFrontEndSignalInfo function
*
* getFrontEndSignalInfo:
*       This function gets the frontend signal information.
**************************************************************************************************/

/**
* @Test Case Number: 1
* @brief: Test getFrontEndSignalInfo when PLATFORM_getFrontEndSignalInfo returns ePlatformSystem_OK
* @details: Verify that when PLATFORM_getFrontEndSignalInfo returns ePlatformSystem_OK,
*          the function returns a QVariantMap with the correct data.
* @param[in]    :  None
* @return       :  QVariantMap
*/
TEST_F(Qt_PluginsSignalQualityTest, GetFrontEndSignalInfoTestPositive)
{
    // Arrange
    unsigned char is_tuner_locked = TEST_TUNER_LOCKED;
    unsigned char sig_strength = TEST_SIGNAL_STRENGTH;
    unsigned char sig_margin = TEST_SIGNAL_MARGIN;
    unsigned short int cnr = TEST_CNR;
   EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
        PLATFORM_getFrontEndSignalInfo(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(is_tuner_locked), SetArgPointee<1>(sig_strength),
            SetArgPointee<2>(sig_margin), SetArgPointee<3>(cnr), Return(ePlatformSystem_OK)));

    // Act
    QVariantMap result = m_pSignalQuality->getFrontEndSignalInfo();

    // Assert
    ASSERT_EQ(result.size(), EXPECTED_SIGNAL_INFO_SIZE);
    ASSERT_TRUE(result.contains(TUNER_TUNING_STATUS));
    ASSERT_TRUE(result.contains(TUNER_SIGNAL_STRENGTH));
    ASSERT_TRUE(result.contains(TUNER_SIGNAL_LEVEL));
    ASSERT_TRUE(result.contains(TUNER_SIGNAL_QUALITY));
    ASSERT_TRUE(result.contains(CARRIER_NOISE_RATIO));

    ASSERT_EQ(result[TUNER_TUNING_STATUS].toBool(), EXPECTED_TUNER_LOCKED);
    ASSERT_EQ(result[TUNER_SIGNAL_STRENGTH].toInt(), EXPECTED_SIGNAL_STRENGTH);
    ASSERT_EQ(result[TUNER_SIGNAL_LEVEL].toInt(), EXPECTED_SIGNAL_LEVEL);
    ASSERT_EQ(result[TUNER_SIGNAL_QUALITY].toInt(), EXPECTED_SIGNAL_QUALITY);
    ASSERT_EQ(result[CARRIER_NOISE_RATIO].toInt(), EXPECTED_CNR);
}

/**
* @Test Case Number: 2
* @brief: Test getFrontEndSignalInfo when PLATFORM_getFrontEndSignalInfo returns ePlatformSystem_Error
* @details: Verify that when PLATFORM_getFrontEndSignalInfo returns ePlatformSystem_Error,
*          the function returns an empty QVariantMap.
* @param[in]    :  None
* @return       :  QVariantMap
*/
TEST_F(Qt_PluginsSignalQualityTest, GetFrontEndSignalInfo_FailureTestNegative)
{
    // Arrange
    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
        PLATFORM_getFrontEndSignalInfo(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(ePlatformSystem_Error));

    // Act
    QVariantMap result = m_pSignalQuality->getFrontEndSignalInfo();

    // Assert
    ASSERT_TRUE(result.isEmpty());
}

/**
* @Test Case Number: 3
* @brief: Test getFrontEndSignalInfo when tuner is not locked
* @details: Verify that when PLATFORM_getFrontEndSignalInfo returns ePlatformSystem_OK and tuner is not locked,
*          the function returns a QVariantMap with TUNER_TUNING_STATUS set to false.
* @param[in]    :  None
* @return       :  QVariantMap
*/
TEST_F(Qt_PluginsSignalQualityTest, GetFrontEndSignalInfo_TunerNotLockedTestPositive)
{
    // Arrange
    unsigned char is_tuner_locked = TEST_TUNER_NOT_LOCKED;
    unsigned char sig_strength = TEST_SIGNAL_STRENGTH_ZERO;
    unsigned char sig_margin = TEST_SIGNAL_MARGIN_ZERO;
    unsigned short int cnr = TEST_CNR_ZERO;
    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
        PLATFORM_getFrontEndSignalInfo(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(is_tuner_locked), SetArgPointee<1>(sig_strength),
            SetArgPointee<2>(sig_margin), SetArgPointee<3>(cnr), Return(ePlatformSystem_OK)));

    // Act
    QVariantMap result = m_pSignalQuality->getFrontEndSignalInfo();

    // Assert
    ASSERT_EQ(result.size(), EXPECTED_SIGNAL_INFO_SIZE);
    ASSERT_TRUE(result.contains(TUNER_TUNING_STATUS));
    ASSERT_TRUE(result.contains(TUNER_SIGNAL_STRENGTH));
    ASSERT_TRUE(result.contains(TUNER_SIGNAL_LEVEL));
    ASSERT_TRUE(result.contains(TUNER_SIGNAL_QUALITY));
    ASSERT_TRUE(result.contains(CARRIER_NOISE_RATIO));

    ASSERT_EQ(result[TUNER_TUNING_STATUS].toBool(), EXPECTED_TUNER_NOT_LOCKED);
    ASSERT_EQ(result[TUNER_SIGNAL_STRENGTH].toInt(), EXPECTED_SIGNAL_STRENGTH_ZERO);
    ASSERT_EQ(result[TUNER_SIGNAL_LEVEL].toInt(), EXPECTED_SIGNAL_LEVEL_ZERO);
    ASSERT_EQ(result[TUNER_SIGNAL_QUALITY].toInt(), EXPECTED_SIGNAL_QUALITY_ZERO);
    ASSERT_EQ(result[CARRIER_NOISE_RATIO].toInt(), EXPECTED_CNR_ZERO);
}

/**
* @Test Case Number: 4
* @brief: Test getFrontEndSignalInfo with maximum values for tuner lock, signal strength, signal margin, and CNR.
* @details: Verify that when PLATFORM_getFrontEndSignalInfo returns ePlatformSystem_OK with maximum values,
*          the function returns a QVariantMap with the correct data.
* @param[in]    :  None
* @return       :  QVariantMap
*/
TEST_F(Qt_PluginsSignalQualityTest, GetFrontEndSignalInfo_MaxValuesTestPositive)
{
    // Arrange
    unsigned char is_tuner_locked = TEST_TUNER_LOCKED;
    unsigned char sig_strength = TEST_SIGNAL_STRENGTH_MAX;
    unsigned char sig_margin = TEST_SIGNAL_MARGIN_MAX;
    unsigned short int cnr = TEST_CNR_MAX;
    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
        PLATFORM_getFrontEndSignalInfo(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(is_tuner_locked), SetArgPointee<1>(sig_strength),
            SetArgPointee<2>(sig_margin), SetArgPointee<3>(cnr), Return(ePlatformSystem_OK)));

    // Act
    QVariantMap result = m_pSignalQuality->getFrontEndSignalInfo();

    // Assert
    ASSERT_EQ(result.size(), EXPECTED_SIGNAL_INFO_SIZE);
    ASSERT_TRUE(result.contains(TUNER_TUNING_STATUS));
    ASSERT_TRUE(result.contains(TUNER_SIGNAL_STRENGTH));
    ASSERT_TRUE(result.contains(TUNER_SIGNAL_LEVEL));
    ASSERT_TRUE(result.contains(TUNER_SIGNAL_QUALITY));
    ASSERT_TRUE(result.contains(CARRIER_NOISE_RATIO));

    ASSERT_EQ(result[TUNER_TUNING_STATUS].toBool(), true);
    ASSERT_EQ(result[TUNER_SIGNAL_STRENGTH].toInt(), EXPECTED_SIGNAL_STRENGTH_MAX);
    ASSERT_EQ(result[TUNER_SIGNAL_LEVEL].toInt(), EXPECTED_SIGNAL_LEVEL_MAX);
    ASSERT_EQ(result[TUNER_SIGNAL_QUALITY].toInt(), EXPECTED_SIGNAL_QUALITY_MAX);
    ASSERT_EQ(result[CARRIER_NOISE_RATIO].toInt(), EXPECTED_CNR_MAX);
}
