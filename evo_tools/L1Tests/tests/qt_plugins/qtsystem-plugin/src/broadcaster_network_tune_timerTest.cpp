/*
 * Copyright (c) Synamedia Limited 2026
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
 * broadcaster_network_tune_timerTest.cpp
 * ============================
 *
 * @Author - bdevaiah@synamedia.com
 * @Created date - 19-01-2026
 *
 * @brief This file contains the Test case implementation for qt_plugins/qtsystem-plugin/src/broadcaster_network_tune_timer.cpp file.
 *        It has UNIT test cases for clearTimer.
 */

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "qtsystem_pluginMock.h"

using namespace stbsystem;
using namespace ::testing;

namespace
{
    class Qt_PluginsBroadcasterNetworkTuneTimerMocks : public ::testing::NiceMock<Qt_PluginsSystemPlatformApiMock>
    {
    public:
        Qt_PluginsBroadcasterNetworkTuneTimerMocks() {}
        ~Qt_PluginsBroadcasterNetworkTuneTimerMocks() {}
    };

class Qt_PluginsBroadcasterNetworkTuneTimerTest : public EvoBaseFixture<Qt_PluginsBroadcasterNetworkTuneTimerMocks>
{
public:
    Qt_PluginsBroadcasterNetworkTuneTimerTest() : m_pBroadcasterNetworkTuneTimer(new BroadcasterNetworkTuneTimer()) {}
    ~Qt_PluginsBroadcasterNetworkTuneTimerTest() { delete m_pBroadcasterNetworkTuneTimer; }
    void SetUp(){}
    void TearDown(){}
protected:
    BroadcasterNetworkTuneTimer* m_pBroadcasterNetworkTuneTimer;
};

}

/**************************************************************************************************
* Unit Test functions for clearTimer function
*
* clearTimer:
*       This function clears the broadcaster network tune timer by calling the platform API.
**************************************************************************************************/

/**
* @Test Case Number: 1
* @brief: Test clearTimer when PLATFORM_clearBroadcasterNetworkTuneTimer is called successfully
* @details: Verify that when clearTimer is invoked, it calls PLATFORM_clearBroadcasterNetworkTuneTimer
*          exactly once.
* @param[in]    :  None
* @return       :  void
**/
TEST_F(Qt_PluginsBroadcasterNetworkTuneTimerTest, ClearTimer_SuccessTestPositive)
{
    // Arrange
    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
        PLATFORM_clearBroadcasterNetworkTuneTimer())
        .Times(1);

    // Act
    m_pBroadcasterNetworkTuneTimer->clearTimer();

    // Assert - verified by EXPECT_CALL
}

/**
* @Test Case Number: 2
* @brief: Test clearTimer when called multiple times
* @details: Verify that when clearTimer is invoked multiple times,
*          PLATFORM_clearBroadcasterNetworkTuneTimer is called the same number of times.
* @param[in]    :  None
* @return       :  void
**/
TEST_F(Qt_PluginsBroadcasterNetworkTuneTimerTest, ClearTimer_MultipleCallsTestPositive)
{
    // Arrange
    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
        PLATFORM_clearBroadcasterNetworkTuneTimer())
        .Times(3);

    // Act
    m_pBroadcasterNetworkTuneTimer->clearTimer();
    m_pBroadcasterNetworkTuneTimer->clearTimer();
    m_pBroadcasterNetworkTuneTimer->clearTimer();

    // Assert - verified by EXPECT_CALL
}

/**
* @Test Case Number: 3
* @brief: Test clearTimer to ensure no crash when called on valid object
* @details: Verify that clearTimer executes successfully without any crash
*          when called on a properly initialized object.
* @param[in]    :  None
* @return       :  void
**/
TEST_F(Qt_PluginsBroadcasterNetworkTuneTimerTest, ClearTimer_NoReturnValueTestPositive)
{
    // Arrange
    EXPECT_CALL(GetInstance<Qt_PluginsSystemPlatformApiMock>(),
        PLATFORM_clearBroadcasterNetworkTuneTimer())
        .Times(1);

    // Act & Assert - should not crash
    EXPECT_NO_THROW(m_pBroadcasterNetworkTuneTimer->clearTimer());

    // Assert - verified by EXPECT_CALL
}
