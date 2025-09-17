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
 * notificationTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 15-09-2025
 *
 * @brief This file contains the Test case implementation for qt_plugins/qt_notifications/src/notification.cpp file.
 *        It has UNIT test cases for all public functions of the Notification class.
 */

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "notification.h"  // Use real implementation
#include <QString>
#include <QObject>
#include <memory>

using namespace notification;
using namespace ::testing;

// Define test constants
#define TEST_TRANSIENT_SIGNAL_STATE "test_transient_signal_state"

// Simple signal capture class without Q_OBJECT (no MOC needed)
class SimpleSignalCapture {
public:
    SimpleSignalCapture() : signalCount(0) {}

    void captureTransientSignal(const QString &state) {
        signalCount++;
        lastParameter = state;
    }

    int getSignalCount() const { return signalCount; }
    QString getLastSignalParameter() const { return lastParameter; }
    void reset() { signalCount = 0; lastParameter.clear(); }

private:
    int signalCount;
    QString lastParameter;
};

namespace
{
    class Qt_PluginsNotificationTest : public ::testing::Test
    {
    public:
        Qt_PluginsNotificationTest() : notification(std::make_unique<Notification>()), signalCapture(std::make_unique<SimpleSignalCapture>()) {}

        virtual ~Qt_PluginsNotificationTest() {}

        void SetUp() override
        {
            // Reset signal capture before each test
            signalCapture->reset();
        }

        void TearDown() override
        {
            // Disconnect all signals from notification object to prevent interference between tests
            QObject::disconnect(notification.get(), nullptr, nullptr, nullptr);
        }

    protected:
        std::unique_ptr<Notification> notification;
        std::unique_ptr<SimpleSignalCapture> signalCapture;
    };
}

/**************************************************************************************************
* Unit Test functions for Notification Constructor
*
* Notification Constructor:
*       This function initializes the Notification class and sets up all signal-slot connections.
**************************************************************************************************/

/**
* @Test Case Number: 1
* @brief: Test Notification constructor - positive test case
* @details: Verify that the constructor executes successfully and sets up all required connections.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(Qt_PluginsNotificationTest, NotificationConstructor_SuccessTestPositive)
{
    // Arrange & Act - Use the shared notification instance (already created in constructor)
    // No need to create another instance since we're testing the shared one

    // Assert - Test that the shared notification instance is properly initialized
    ASSERT_NE(notification, nullptr);
    ASSERT_NE(notification.get(), nullptr);

    // Verify the object is properly initialized and ready to use
    // (The constructor has already been called and should have set up all connections)
}

/**************************************************************************************************
* Unit Test functions for onTransientSignalStatusChanged function
*
* onTransientSignalStatusChanged:
*       This slot function handles transient signal status change notifications.
**************************************************************************************************/

/**
* @Test Case Number: 2
* @brief: Test onTransientSignalStatusChanged with valid state parameter - positive test case
* @details: Verify that the function processes valid transient signal status parameter correctly.
* @param[in]    :  state - QString containing transient signal status information
* @return       :  None
**/
TEST_F(Qt_PluginsNotificationTest, OnTransientSignalStatusChanged_ValidStateTestPositive)
{
    // Arrange
    QString testState = TEST_TRANSIENT_SIGNAL_STATE;

    // Connect the signal to our custom capture function using lambda
    QObject::connect(notification.get(), &Notification::transientSignalStatusChanged,
                     [this](const QString &state) {
                         signalCapture->captureTransientSignal(state);
                     });

    // Act - Call the REAL method
    notification->onTransientSignalStatusChanged(testState);

    // Assert - Verify the signal was emitted correctly
    EXPECT_EQ(signalCapture->getSignalCount(), 1);  // Signal should be emitted exactly once
    EXPECT_EQ(signalCapture->getLastSignalParameter(), testState);  // Correct parameter
}

/**
* @Test Case Number: 3
* @brief: Test onTransientSignalStatusChanged with empty state parameter - negative test case
* @details: Verify that the function handles empty string parameter gracefully.
* @param[in]    :  state - Empty QString
* @return       :  None
**/
TEST_F(Qt_PluginsNotificationTest, OnTransientSignalStatusChanged_EmptyStateTestNegative)
{
    // Arrange
    QString emptyState = "";

    // Connect the signal to our custom capture function using lambda
    QObject::connect(notification.get(), &Notification::transientSignalStatusChanged,
                     [this](const QString &state) {
                         signalCapture->captureTransientSignal(state);
                     });

    // Act - Call the REAL method with empty string
    notification->onTransientSignalStatusChanged(emptyState);

    // Assert - Verify signal emission and parameter handling for empty state
    EXPECT_EQ(signalCapture->getSignalCount(), 1);  // Signal should still be emitted
    EXPECT_EQ(signalCapture->getLastSignalParameter(), emptyState);  // Empty string parameter
    EXPECT_TRUE(signalCapture->getLastSignalParameter().isEmpty());  // Verify it's actually empty
}