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
 * @file standbyTest.cpp
 * @brief This file contains the Test case implementation for qt_plugins/qtsystem-plugin/src/standby.cpp file.
 *        It has UNIT test cases for getAutostandbySettings ,setAutostandbySettings,
*         setPowerState and getPowerState functions.
 * @author [Rohan Alli]
 * @date [30-04-2025]
 */
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "standby.h"
#include "qtsystem_pluginMock.h"

using namespace ::testing;
using namespace stbsystem;

#define TEST_AUTOSTANDBY_MODE (0x1)
#define TEST_AUTOSTANDBY_START_TIME (100)
#define TEST_AUTOSTANDBY_END_TIME (200)
#define TEST_AUTOSTANDBY_INACTIVE_PERIOD (30)
#define TEST_AUTOSTANDBY_WARNING_PERIOD (0x2)

#define DEFAULT_AUTOSTANDBY_MODE (0)
#define DEFAULT_AUTOSTANDBY_START_TIME (0)
#define DEFAULT_AUTOSTANDBY_END_TIME (0)
#define DEFAULT_AUTOSTANDBY_INACTIVE_PERIOD (0)
#define DEFAULT_AUTOSTANDBY_WARNING_PERIOD (0)
#define INVALID_POWER_STATE  (-1)
#define VALID_POWER_STATE  (1)
#define MIN_POWER_STATE (0)

// Added macros for expected values in assertions
#define EXPECTED_AUTOSTANDBY_SETTINGS_SIZE (5)
#define EXPECTED_AUTOSTANDBY_MODE (0)
#define EXPECTED_AUTOSTANDBY_START_TIME (0)
#define EXPECTED_AUTOSTANDBY_END_TIME  (0)
#define EXPECTED_AUTOSTANDBY_INACTIVITY_PERIOD  (0)
#define EXPECTED_AUTOSTANDBY_WARNING_PERIOD  (0)

class Qt_PluginsStandbyMocks : public ::testing::NiceMock<Qt_PluginsSystemPlatformApiMock>
{
public:
    Qt_PluginsStandbyMocks() {}
    ~Qt_PluginsStandbyMocks() {}
};

class Qt_PluginsStandbyTest : public EvoBaseFixture<Qt_PluginsStandbyMocks>
{
public:
    Qt_PluginsStandbyTest() : m_pStandby(new Standby()) {}
    ~Qt_PluginsStandbyTest() { delete m_pStandby; }
    void SetUp(){}
    void TearDown(){}
protected:
    Standby *m_pStandby;
};

/**************************************************************************************************
* Unit Test functions for getAutostandbySettings and setAutostandbySettings function
*
* getAutostandbySettings:
*       This function gets the autostandby settings.
* setAutostandbySettings:
*       This function sets the autostandby settings.
**************************************************************************************************/

/**
* @Test Case Number: 1
* @brief: Test getAutostandbySettings when PLATFORM_getAutostandbySettings returns ePlatformSystem_OK
* @details: Verify that when PLATFORM_getAutostandbySettings returns ePlatformSystem_OK,
*          the function returns a QVariantMap with the correct data.
* @param[in]    :  None
* @return       :  QVariantMap
*/
TEST_F(Qt_PluginsStandbyTest, GetAutostandbySettingsTestPositive)
{
    // Arrange
    unsigned char mode = TEST_AUTOSTANDBY_MODE;
    unsigned short int startTime = TEST_AUTOSTANDBY_START_TIME;
    unsigned short int endTime = TEST_AUTOSTANDBY_END_TIME;
    unsigned short int inactivePeriod = TEST_AUTOSTANDBY_INACTIVE_PERIOD;
    unsigned char warningPeriod = TEST_AUTOSTANDBY_WARNING_PERIOD;

    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
        PLATFORM_getAutostandbySettings(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(mode), SetArgPointee<1>(startTime),SetArgPointee<2>(endTime),
            SetArgPointee<3>(inactivePeriod), SetArgPointee<4>(warningPeriod), Return(ePlatformSystem_OK)));

    // Act
    QVariantMap result = m_pStandby->getAutostandbySettings();

    // Assert
    ASSERT_EQ(result.size(), EXPECTED_AUTOSTANDBY_SETTINGS_SIZE);
    ASSERT_TRUE(result.contains(MODE));
    ASSERT_TRUE(result.contains(START_TIME));
    ASSERT_TRUE(result.contains(END_TIME));
    ASSERT_TRUE(result.contains(INACTIVITY_PERIOD));
    ASSERT_TRUE(result.contains(WARNING_PERIOD));

    ASSERT_EQ(result[MODE].toInt(), TEST_AUTOSTANDBY_MODE);
    ASSERT_EQ(result[START_TIME].toInt(), TEST_AUTOSTANDBY_START_TIME);
    ASSERT_EQ(result[END_TIME].toInt(), TEST_AUTOSTANDBY_END_TIME);
    ASSERT_EQ(result[INACTIVITY_PERIOD].toInt(), TEST_AUTOSTANDBY_INACTIVE_PERIOD);
    ASSERT_EQ(result[WARNING_PERIOD].toInt(), TEST_AUTOSTANDBY_WARNING_PERIOD);
}

/**
* @Test Case Number: 2
* @brief: Test getAutostandbySettings when PLATFORM_getAutostandbySettings returns ePlatformSystem_Error
* @details: Verify that when PLATFORM_getAutostandbySettings returns ePlatformSystem_Error,
*          the function returns an empty QVariantMap.
* @param[in]    :  None
* @return       :  QVariantMap
*/
TEST_F(Qt_PluginsStandbyTest, GetAutostandbySettings_FailureTestNegative)
{
    // Arrange
    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
        PLATFORM_getAutostandbySettings(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(ePlatformSystem_Error));

    // Act
    QVariantMap result = m_pStandby->getAutostandbySettings();

    // Assert
    ASSERT_TRUE(result.isEmpty());
}

/**
* @Test Case Number: 3
* @brief: Test getAutostandbySettings when PLATFORM_getAutostandbySettings returns max values
* @details: Verify that when PLATFORM_getAutostandbySettings returns max values,
*          the function returns a QVariantMap with the correct data.
* @param[in]    :  None
* @return       :  QVariantMap
*/
TEST_F(Qt_PluginsStandbyTest, GetAutostandbySettings_MaxValuesTestPositive)
{
    // Arrange
    unsigned char mode = std::numeric_limits<unsigned char>::max();
    unsigned short int startTime = std::numeric_limits<unsigned short>::max();
    unsigned short int endTime = std::numeric_limits<unsigned short>::max();
    unsigned short int inactivePeriod = std::numeric_limits<unsigned short>::max();
    unsigned char warningPeriod = std::numeric_limits<unsigned char>::max();
    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
        PLATFORM_getAutostandbySettings(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(mode), SetArgPointee<1>(startTime),
            SetArgPointee<2>(endTime), SetArgPointee<3>(inactivePeriod), SetArgPointee<4>(warningPeriod),
          Return(ePlatformSystem_OK)));

    // Act
    QVariantMap result = m_pStandby->getAutostandbySettings();

    // Assert
    ASSERT_EQ(result.size(), EXPECTED_AUTOSTANDBY_SETTINGS_SIZE);
    ASSERT_EQ(result[MODE].toInt(), std::numeric_limits<unsigned char>::max());
    ASSERT_EQ(result[START_TIME].toInt(), std::numeric_limits<unsigned short>::max());
    ASSERT_EQ(result[END_TIME].toInt(), std::numeric_limits<unsigned short>::max());
    ASSERT_EQ(result[INACTIVITY_PERIOD].toInt(), std::numeric_limits<unsigned short>::max());
    ASSERT_EQ(result[WARNING_PERIOD].toInt(), std::numeric_limits<unsigned char>::max());
}

/**
* @Test Case Number: 4
* @brief: Test getAutostandbySettings when PLATFORM_getAutostandbySettings returns 0 values
* @details: Verify that when PLATFORM_getAutostandbySettings returns 0 values,
*          the function returns a QVariantMap with the correct data.
* @param[in]    :  None
* @return       :  QVariantMap
*/
TEST_F(Qt_PluginsStandbyTest, GetAutostandbySettings_ZeroValuesTestPositive)
{
    // Arrange
    char mode = DEFAULT_AUTOSTANDBY_MODE;
    ushort startTime = DEFAULT_AUTOSTANDBY_START_TIME;
    ushort endTime = DEFAULT_AUTOSTANDBY_END_TIME;
    ushort inactivePeriod = DEFAULT_AUTOSTANDBY_INACTIVE_PERIOD;
    char warningPeriod = DEFAULT_AUTOSTANDBY_WARNING_PERIOD;

    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
        PLATFORM_getAutostandbySettings(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(mode), SetArgPointee<1>(startTime),
            SetArgPointee<2>(endTime), SetArgPointee<3>(inactivePeriod), SetArgPointee<4>(warningPeriod),
          Return(ePlatformSystem_OK)));

    // Act
    QVariantMap result = m_pStandby->getAutostandbySettings();

    // Assert
    ASSERT_EQ(result[MODE].toInt(), EXPECTED_AUTOSTANDBY_MODE);
    ASSERT_EQ(result[START_TIME].toInt(), EXPECTED_AUTOSTANDBY_START_TIME);
    ASSERT_EQ(result[END_TIME].toInt(), EXPECTED_AUTOSTANDBY_END_TIME);
    ASSERT_EQ(result[INACTIVITY_PERIOD].toInt(), EXPECTED_AUTOSTANDBY_INACTIVITY_PERIOD);
    ASSERT_EQ(result[WARNING_PERIOD].toInt(), EXPECTED_AUTOSTANDBY_WARNING_PERIOD);

}
/**
* @Test Case Number: 5
* @brief: Test setAutostandbySettings with valid parameters
* @details: Verify that setAutostandbySettings correctly calls PLATFORM_setAutostandbySettings
*            with the provided parameters.
* @param[in]    :  None
* @return       :  None
*/
TEST_F(Qt_PluginsStandbyTest, SetAutostandbySettings_ValidParametersTestPositive)
{
    // Arrange
    char mode = TEST_AUTOSTANDBY_MODE;
    ushort startTime = TEST_AUTOSTANDBY_START_TIME;
    ushort endTime = TEST_AUTOSTANDBY_END_TIME;
    ushort inactivePeriod = TEST_AUTOSTANDBY_INACTIVE_PERIOD;
    char warningPeriod = TEST_AUTOSTANDBY_WARNING_PERIOD;
    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
        PLATFORM_setAutostandbySettings(mode, startTime, endTime, inactivePeriod, warningPeriod))
        .Times(1);

    // Act
    m_pStandby->setAutostandbySettings(mode, startTime, endTime, inactivePeriod, warningPeriod);

    // Assert
    // No direct assertion possible, as the function has void return type.
    // We rely on EXPECT_CALL to verify that the function was called correctly.
}

/**
* @Test Case Number: 6
* @brief: Test setAutostandbySettings with zero values
* @details: Verify that setAutostandbySettings correctly calls PLATFORM_setAutostandbySettings 
*         with zero values.
* @param[in]    :  None
* @return       :  None
*/
TEST_F(Qt_PluginsStandbyTest, SetAutostandbySettings_ZeroValuesTestPositive)
{
    // Arrange
    char mode = DEFAULT_AUTOSTANDBY_MODE;
    ushort startTime = DEFAULT_AUTOSTANDBY_START_TIME;
    ushort endTime = DEFAULT_AUTOSTANDBY_END_TIME;
    ushort inactivePeriod = DEFAULT_AUTOSTANDBY_INACTIVE_PERIOD;
    char warningPeriod = DEFAULT_AUTOSTANDBY_WARNING_PERIOD;
EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
        PLATFORM_setAutostandbySettings(mode, startTime, endTime, inactivePeriod, warningPeriod))
        .Times(1);

    // Act
    m_pStandby->setAutostandbySettings(mode, startTime, endTime, inactivePeriod, warningPeriod);

    // Assert
    // No direct assertion possible, as the function has void return type.
    // We rely on EXPECT_CALL to verify that the function was called correctly.
}

/**
* @Test Case Number: 7
* @brief: Test setAutostandbySettings with maximum values
* @details: Verify that setAutostandbySettings correctly calls PLATFORM_setAutostandbySettings with maximum values.
* @param[in]    :  None
* @return       :  None
*/
TEST_F(Qt_PluginsStandbyTest, SetAutostandbySettings_MaximumValuesTestPositive)
{
    // Arrange
    char mode = std::numeric_limits<unsigned char>::max();
    ushort startTime = std::numeric_limits<unsigned short>::max();
    ushort endTime = std::numeric_limits<unsigned short>::max();
    ushort inactivePeriod = std::numeric_limits<unsigned short>::max();
    char warningPeriod = std::numeric_limits<unsigned char>::max();
   EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
        PLATFORM_setAutostandbySettings(mode, startTime, endTime, inactivePeriod, warningPeriod))
        .Times(1);

    // Act
    m_pStandby->setAutostandbySettings(mode, startTime, endTime, inactivePeriod, warningPeriod);

    // Assert
    // No direct assertion possible, as the function has void return type.
    // We rely on EXPECT_CALL to verify that the function was called correctly.
}

/**
* @Test Case Number: 8
* @brief: Test setPowerState with a valid power state
* @details: Verify that setPowerState correctly calls PLATFORM_setStandby with the provided power state.
* @param[in]    :  None
* @return       :  None
*/
TEST_F(Qt_PluginsStandbyTest, SetPowerState_ValidPowerStateTestPositive)
{
    // Arrange
    int powerState = VALID_POWER_STATE; // Example valid power state
    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(), PLATFORM_setStandby(powerState))
        .Times(1);

    // Act
    m_pStandby->setPowerState(powerState);

    // Assert
    // No direct assertion possible, as the function has void return type.
    // We rely on EXPECT_CALL to verify that the function was called correctly.
}

/**
* @Test Case Number: 9
* @brief: Test setPowerState with an invalid power state
* @details: Verify that setPowerState handles invalid power states gracefully.
* @param[in]    :  None
* @return       :  None
*/
TEST_F(Qt_PluginsStandbyTest, SetPowerState_InvalidPowerStateTestNegative)
{
    // Arrange
    int powerState = INVALID_POWER_STATE; // Example invalid power state
    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(), PLATFORM_setStandby(powerState))
        .Times(1);

    // Act
    m_pStandby->setPowerState(powerState);

    // Assert
    // No direct assertion possible, as the function has void return type.
    // We rely on EXPECT_CALL to verify that the function was called correctly.
}

/**
* @Test Case Number: 10
* @brief: Test getPowerState when PLATFORM_getStandby returns a valid power state
* @details: Verify that getPowerState correctly retrieves the power state from PLATFORM_getStandby.
* @param[in]    :  None
* @return       :  int
*/
TEST_F(Qt_PluginsStandbyTest, GetPowerState_ValidPowerStateTestPositive)
{
    // Arrange
    int expectedPowerState = VALID_POWER_STATE; // Example valid power state
    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(), PLATFORM_getStandby())
        .Times(1)
        .WillOnce(Return(expectedPowerState));

    // Act
    int powerState = m_pStandby->getPowerState();

    // Assert
    ASSERT_EQ(powerState, expectedPowerState);
}

/**
* @Test Case Number: 11
* @brief: Test getPowerState when PLATFORM_getStandby returns an invalid power state
* @details: Verify that getPowerState handles invalid power states gracefully.
* @param[in]    :  None
* @return       :  int
*/
TEST_F(Qt_PluginsStandbyTest, GetPowerState_InvalidPowerStateTestNegative)
{
    // Arrange
    int expectedPowerState = INVALID_POWER_STATE; // Example invalid power state
    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(), PLATFORM_getStandby())
        .Times(1)
        .WillOnce(Return(expectedPowerState));

    // Act
    int powerState = m_pStandby->getPowerState();

    // Assert
    ASSERT_EQ(powerState, expectedPowerState);
}

/**
* @Test Case Number: 12
* @brief: Test setPowerState with boundary values
* @details: Verify that setPowerState correctly handles boundary values for power state.
* @param[in]    :  None
* @return       :  None
*/
TEST_F(Qt_PluginsStandbyTest, GetPowerState_BoundaryValuesTest)
{
    // Arrange
    int minPowerState = MIN_POWER_STATE; // Minimum valid power state
    int maxPowerState = std::numeric_limits<int>::max(); // Maximum valid power state

    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(), PLATFORM_setStandby(minPowerState))
        .Times(1);
    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(), PLATFORM_setStandby(maxPowerState))
        .Times(1);

    // Act
    m_pStandby->setPowerState(minPowerState);
    m_pStandby->setPowerState(maxPowerState);

    // Assert
    // No direct assertion possible, as the function has void return type.
    // We rely on EXPECT_CALL to verify that the function was called correctly.
}

