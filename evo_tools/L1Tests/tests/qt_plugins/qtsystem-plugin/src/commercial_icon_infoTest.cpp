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
 * commercial_icon_infoTest.cpp
 * ============================
 *
 * @Author - [Rohan Alli]
 * @Created date - [25-04-2025]
 *
 * @brief This file contains the Test case implementation for qt_plugins/qtsystem-plugin/src/commercial_icon_info.cpp file.
 *        It has UNIT test cases for getCommercialIconInfo.
 */

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "qtsystem_pluginMock.h"
#include <limits>
#include <string>

using namespace stbsystem;
using namespace ::testing;

// Define macros for commercial icon info values
#define TEST_START_POSITION_X         (10)
#define TEST_START_POSITION_Y         (20)
#define TEST_MOVE_AROUND_POSITION     (1)
#define TEST_MOVE_AROUND_TIMER        (500)
#define TEST_ICON_FILE_PATH           "/mnt/flash/icon/test_icon.png"
#define TEST_EMPTY_ICON_FILE_PATH     ""
#define TEST_MAXIMUM_ICON_FILE_PATH   (255)

namespace
{
    class Qt_PluginsCommercialIconInfoMocks : public ::testing::NiceMock<Qt_PluginsSystemPlatformApiMock>
    {
    public:
        Qt_PluginsCommercialIconInfoMocks() {}
        ~Qt_PluginsCommercialIconInfoMocks() {}
    };

class Qt_PluginsCommercialIconInfoTest : public EvoBaseFixture<Qt_PluginsCommercialIconInfoMocks>
{
public:
    void SetUp() override
    {
        // Create CommercialIconInfo instance
        commercialIconInfo = new CommercialIconInfo();
        // Initialize result
        result.clear();
    }
    void TearDown() override
    {
    // Clean up CommercialIconInfo instance
        delete commercialIconInfo;
        commercialIconInfo = nullptr;
        result.clear();
    }
protected:
     CommercialIconInfo* commercialIconInfo = nullptr;
     QVariantMap result;
};

}

/**************************************************************************************************
* Unit Test functions for getCommercialIconInfo function
*
* getCommercialIconInfo:
*       This function gets the commercial icon information from the platform.
**************************************************************************************************/

/**
* @Test Case Number: 1
* @brief: Test getCommercialIconInfo when PLATFORM_getCommercialIconInfo returns ePlatformSystem_OK
* @details: Verify that when PLATFORM_getCommercialIconInfo returns ePlatformSystem_OK,
*          the function returns a QVariantMap with the correct data.
* @param[in]    :  None
* @return       :  QVariantMap
**/
TEST_F(Qt_PluginsCommercialIconInfoTest, GetCommercialIconInfo_SuccessTestPositive)
{
    // Arrange
    COMMERCIAL_ICON_INFO mock_commercial_icon_info = {TEST_START_POSITION_X, TEST_START_POSITION_Y,
        TEST_MOVE_AROUND_POSITION, TEST_MOVE_AROUND_TIMER, TEST_ICON_FILE_PATH};
    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
        PLATFORM_getCommercialIconInfo(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(mock_commercial_icon_info),
        Return(ePlatformSystem_OK)));

    // Act
    result = commercialIconInfo->getCommercialIconInfo();

    // Assert
    ASSERT_EQ(result.size(), 5);
    ASSERT_TRUE(result.contains(START_POSITION_X));
    ASSERT_TRUE(result.contains(START_POSITION_Y));
    ASSERT_TRUE(result.contains(ICON_FILE_PATH));
    ASSERT_TRUE(result.contains(MOVE_AROUND_POSITION));
    ASSERT_TRUE(result.contains(MOVE_AROUND_TIMER));

    ASSERT_EQ(result[START_POSITION_X].toInt(), TEST_START_POSITION_X);
    ASSERT_EQ(result[START_POSITION_Y].toInt(), TEST_START_POSITION_Y);
    ASSERT_EQ(result[ICON_FILE_PATH].toString().toStdString(), TEST_ICON_FILE_PATH);
    ASSERT_EQ(result[MOVE_AROUND_POSITION].toInt(), TEST_MOVE_AROUND_POSITION);
    ASSERT_EQ(result[MOVE_AROUND_TIMER].toULongLong(), TEST_MOVE_AROUND_TIMER);
}


/**
* @Test Case Number: 2
* @brief: Test getCommercialIconInfo when PLATFORM_getCommercialIconInfo returns ePlatformSystem_Error
* @details: Verify that when PLATFORM_getCommercialIconInfo returns ePlatformSystem_Error,
*          the function returns an empty QVariantMap.
* @param[in]    :  None
* @return       :  QVariantMap
**/
TEST_F(Qt_PluginsCommercialIconInfoTest, GetCommercialIconInfo_FailureTestNegative)
{
    // Arrange
    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
        PLATFORM_getCommercialIconInfo(testing::_))
        .Times(1)
        .WillOnce(Return(ePlatformSystem_Error));
    // Act
    result = commercialIconInfo->getCommercialIconInfo();

    // Assert
    ASSERT_TRUE(result.isEmpty());
}

/**
* @Test Case Number: 3
* @brief: Test getCommercialIconInfo with empty icon file path
* @details: Verify that when PLATFORM_getCommercialIconInfo returns ePlatformSystem_OK
*          and icon_file is empty, the function returns a QVariantMap with empty icon file path.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(Qt_PluginsCommercialIconInfoTest, GetCommercialIconInfo_EmptyIconFilePathTestPositive) {
    // Arrange
    COMMERCIAL_ICON_INFO mock_commercial_icon_info = {TEST_START_POSITION_X,
        TEST_START_POSITION_Y, TEST_MOVE_AROUND_POSITION,
        TEST_MOVE_AROUND_TIMER, TEST_EMPTY_ICON_FILE_PATH};
    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
        PLATFORM_getCommercialIconInfo(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(mock_commercial_icon_info),
        Return(ePlatformSystem_OK)));

    // Act
    result = commercialIconInfo->getCommercialIconInfo();

    // Assert
    ASSERT_EQ(result.size(), 5);
    ASSERT_TRUE(result.contains(START_POSITION_X));
    ASSERT_TRUE(result.contains(START_POSITION_Y));
    ASSERT_TRUE(result.contains(ICON_FILE_PATH));
    ASSERT_TRUE(result.contains(MOVE_AROUND_POSITION));
    ASSERT_TRUE(result.contains(MOVE_AROUND_TIMER));

    ASSERT_EQ(result[START_POSITION_X].toInt(), TEST_START_POSITION_X);
    ASSERT_EQ(result[START_POSITION_Y].toInt(), TEST_START_POSITION_Y);
    ASSERT_EQ(result[ICON_FILE_PATH].toString(), TEST_EMPTY_ICON_FILE_PATH);
    ASSERT_EQ(result[MOVE_AROUND_POSITION].toInt(), TEST_MOVE_AROUND_POSITION);
    ASSERT_EQ(result[MOVE_AROUND_TIMER].toULongLong(), TEST_MOVE_AROUND_TIMER);
}

/**
* @Test Case Number: 4
* @brief: Test getCommercialIconInfo with maximum values
* @details: Verify that when PLATFORM_getCommercialIconInfo returns ePlatformSystem_OK
*    and all values are maximum, the function returns a QVariantMap with maximum values.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(Qt_PluginsCommercialIconInfoTest, GetCommercialIconInfo_MaximumValuesTestPositive)
{
    // Arrange
    const unsigned short max_ushort = 65535; // Explicit maximum value for unsigned short
    const signed short max_sshortint = std::numeric_limits<signed short int>::max();
    const unsigned long long max_ullong = std::numeric_limits<unsigned long long>::max(); // Use std::numeric_limits
    std::string max_length_icon_path(TEST_MAXIMUM_ICON_FILE_PATH, 'a'); // Create a string of 255 'a' characters
    COMMERCIAL_ICON_INFO mock_commercial_icon_info = {max_ushort, max_ushort, max_sshortint, max_ullong, ""};

    strncpy(mock_commercial_icon_info.icon_file, max_length_icon_path.c_str(), sizeof(mock_commercial_icon_info.icon_file) - 1);
    mock_commercial_icon_info.icon_file[sizeof(mock_commercial_icon_info.icon_file) - 1] = '\0'; // Ensure null termination

    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
        PLATFORM_getCommercialIconInfo(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(mock_commercial_icon_info),
        Return(ePlatformSystem_OK)));

    // Act
    result = commercialIconInfo->getCommercialIconInfo();

    // Assert
    ASSERT_EQ(result.size(), 5);
    ASSERT_TRUE(result.contains(START_POSITION_X));
    ASSERT_TRUE(result.contains(START_POSITION_Y));
    ASSERT_TRUE(result.contains(ICON_FILE_PATH));
    ASSERT_TRUE(result.contains(MOVE_AROUND_POSITION));
    ASSERT_TRUE(result.contains(MOVE_AROUND_TIMER));

    ASSERT_EQ(result[START_POSITION_X].toInt(), max_ushort);
    ASSERT_EQ(result[START_POSITION_Y].toInt(), max_ushort);
    ASSERT_EQ(result[ICON_FILE_PATH].toString().length(), TEST_MAXIMUM_ICON_FILE_PATH);
    ASSERT_EQ(result[MOVE_AROUND_POSITION].toInt(), max_sshortint);
    ASSERT_EQ(result[MOVE_AROUND_TIMER].toULongLong(), max_ullong);
}

/**
* @Test Case Number: 5
* @brief: Test getCommercialIconInfo with minimum values
* @details: Verify that when PLATFORM_getCommercialIconInfo returns ePlatformSystem_OK
*          and all values are minimum, the function returns a QVariantMap with minimum values.
* @param[in]    :  None
* @return       :  QVariantMap
**/
TEST_F(Qt_PluginsCommercialIconInfoTest, GetCommercialIconInfo_MinimumValuesTestPositive)
{
    // Arrange
    COMMERCIAL_ICON_INFO mock_commercial_icon_info = {0, 0, 0, 0, TEST_EMPTY_ICON_FILE_PATH};
    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
        PLATFORM_getCommercialIconInfo(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(mock_commercial_icon_info),
        Return(ePlatformSystem_OK)));

    // Act
    result = commercialIconInfo->getCommercialIconInfo();

    // Assert
    ASSERT_EQ(result.size(), 5);
    ASSERT_TRUE(result.contains(START_POSITION_X));
    ASSERT_TRUE(result.contains(START_POSITION_Y));
    ASSERT_TRUE(result.contains(ICON_FILE_PATH));
    ASSERT_TRUE(result.contains(MOVE_AROUND_POSITION));
    ASSERT_TRUE(result.contains(MOVE_AROUND_TIMER));

    ASSERT_EQ(result[START_POSITION_X].toInt(), 0);
    ASSERT_EQ(result[START_POSITION_Y].toInt(), 0);
    ASSERT_EQ(result[ICON_FILE_PATH].toString(), TEST_EMPTY_ICON_FILE_PATH);
    ASSERT_EQ(result[MOVE_AROUND_POSITION].toInt(), 0);
    ASSERT_EQ(result[MOVE_AROUND_TIMER].toULongLong(), 0);
}

/**
* @Test Case Number: 6
* @brief: Test getCommercialIconInfo with maximum length icon file path
* @details: Verify that when PLATFORM_getCommercialIconInfo returns ePlatformSystem_OK
*          and icon_file path is maximum length, the function returns a QVariantMap with maximum length icon file path.
* @param[in]    :  None
* @return       :  QVariantMap
**/
TEST_F(Qt_PluginsCommercialIconInfoTest, GetCommercialIconInfo_MaximumLengthIconFilePathTestPositive)
{
    // Arrange
    std::string max_length_icon_path(255, 'a'); // Create a string of 255 'a' characters
    COMMERCIAL_ICON_INFO mock_commercial_icon_info = {TEST_START_POSITION_X, TEST_START_POSITION_Y, 
            TEST_MOVE_AROUND_POSITION, TEST_MOVE_AROUND_TIMER, ""};
    strncpy(mock_commercial_icon_info.icon_file, max_length_icon_path.c_str(), sizeof(mock_commercial_icon_info.icon_file) - 1);
    mock_commercial_icon_info.icon_file[sizeof(mock_commercial_icon_info.icon_file) - 1] = '\0'; // Ensure null termination

    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
        PLATFORM_getCommercialIconInfo(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(mock_commercial_icon_info),
        Return(ePlatformSystem_OK)));

    // Act
    result = commercialIconInfo->getCommercialIconInfo();

    // Assert
    ASSERT_EQ(result.size(), 5);
    ASSERT_TRUE(result.contains(START_POSITION_X));
    ASSERT_TRUE(result.contains(START_POSITION_Y));
    ASSERT_TRUE(result.contains(ICON_FILE_PATH));
    ASSERT_TRUE(result.contains(MOVE_AROUND_POSITION));
    ASSERT_TRUE(result.contains(MOVE_AROUND_TIMER));

    ASSERT_EQ(result[START_POSITION_X].toInt(), TEST_START_POSITION_X);
    ASSERT_EQ(result[START_POSITION_Y].toInt(), TEST_START_POSITION_Y);
    ASSERT_EQ(result[ICON_FILE_PATH].toString().toStdString(), max_length_icon_path);
    ASSERT_EQ(result[MOVE_AROUND_POSITION].toInt(), TEST_MOVE_AROUND_POSITION);
    ASSERT_EQ(result[MOVE_AROUND_TIMER].toULongLong(), TEST_MOVE_AROUND_TIMER);
}

