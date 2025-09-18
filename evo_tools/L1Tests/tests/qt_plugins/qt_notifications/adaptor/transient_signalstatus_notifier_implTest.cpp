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
 * transient_signalstatus_notifier_implTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot / Prabahar Karnamaharajan
 * @Created date - 17-Sep-2025
 *
 * @brief This file contains the Test case implementation for qt_plugins/qt_notifications/adaptor/transient_signalstatus_notifier_impl.cpp file.
 *        It has UNIT test cases for all public functions of the TransientSignalStatusNotifierImpl class.
 */

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "transient_signalstatus_notifier_impl.h"  // Use real implementation
#include "QDBusConnection.h"  // Use mock implementation
#include "notification_adaptor.h"  // Use notification_adaptor instead of TransientSignalStatusNotifierAdaptor
#include <QString>
#include <QObject>
#include <memory>

using namespace ::testing;

// Define test constants
#define TEST_TRANSIENT_SIGNAL_STATE "test_transient_signal_state"
#define TEST_TRANSIENT_SIGNAL_STATE_UPDATED "updated_signal_state"

// Simple signal capture class without Q_OBJECT (no MOC needed)
class SimpleSignalCapture {
public:
    SimpleSignalCapture() : signalCount(0) {}

    void captureTransientSignalStatusChanged(const QString &state) {
        signalCount++;
        lastParameter = state;
    }

    int getSignalCount() const { return signalCount; }
    QString getLastSignalParameter() const { return lastParameter; }
    void reset() {
        signalCount = 0;
        lastParameter.clear();
    }

private:
    int signalCount;
    QString lastParameter;
};

namespace
{
    class TransientSignalStatusNotifierImplTest : public ::testing::Test
    {
    public:
        TransientSignalStatusNotifierImplTest() : signalCapture(std::make_unique<SimpleSignalCapture>()) 
        {
            // Get the singleton instance during construction
            instance = TransientSignalStatusNotifierImpl::getInstance();
        }

        virtual ~TransientSignalStatusNotifierImplTest() {}

        void SetUp() override
        {
            // Disconnect all previous signal connections to ensure clean state for each test
            if (instance) {
                QObject::disconnect(instance, &TransientSignalStatusNotifierImpl::transientSignalStatusChanged, nullptr, nullptr);
            }
        }

        void TearDown() override
        {
            // Clean up any singleton instances between tests
            // Note: Since TransientSignalStatusNotifierImpl is a singleton, we need to be careful
            // not to interfere with other tests. The singleton pattern should handle this.
        }

    protected:
        std::unique_ptr<SimpleSignalCapture> signalCapture;
        TransientSignalStatusNotifierImpl* instance;
    };
}

/**************************************************************************************************
* Unit Test functions for TransientSignalStatusNotifierImpl::getInstance()
*
* getInstance():
*       This static function implements the singleton pattern and returns the unique instance
*       of the TransientSignalStatusNotifierImpl class. It should create the instance on first
*       call and return the same instance on subsequent calls.
**************************************************************************************************/

/**
* @Test Case Number: 1
* @brief: Test getInstance() singleton pattern - positive test case
* @details: Verify that getInstance() returns the same instance on multiple calls, confirming
*          proper singleton behavior.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(TransientSignalStatusNotifierImplTest, GetInstance_SingletonBehavior_SuccessTestPositive)
{
    // Arrange & Act - Get instance multiple times
    TransientSignalStatusNotifierImpl* instance1 = this->instance;
    TransientSignalStatusNotifierImpl* instance2 = TransientSignalStatusNotifierImpl::getInstance();
    TransientSignalStatusNotifierImpl* instance3 = TransientSignalStatusNotifierImpl::getInstance();

    // Assert - All instances should be the same (singleton pattern)
    ASSERT_NE(instance1, nullptr);
    ASSERT_NE(instance2, nullptr); 
    ASSERT_NE(instance3, nullptr);
    
    EXPECT_EQ(instance1, instance2);
    EXPECT_EQ(instance2, instance3);
    EXPECT_EQ(instance1, instance3);
}

/**
* @Test Case Number: 2
* @brief: Test getInstance() D-Bus registration - positive test case
* @details: Verify that getInstance() properly registers the service and object with D-Bus
*          using the mock QDBusConnection. Note: This test doesn't reset mock state since
*          the singleton only registers once during its lifetime.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(TransientSignalStatusNotifierImplTest, GetInstance_DBusRegistration_SuccessTestPositive)
{
    // Arrange - Do NOT reset mock state since singleton only registers once
    // The registration happens during the first getInstance() call in the process
    
    // Act - Get instance (registration may have already happened in previous test)
    TransientSignalStatusNotifierImpl* testInstance = this->instance;

    // Assert - Instance should be created
    ASSERT_NE(testInstance, nullptr);

    // Verify D-Bus service registration (should be recorded from first getInstance() call)
    QString registeredService = QDBusConnection::getLastServiceName();
    EXPECT_EQ(registeredService, QString("com.cisco.notification"));

    // Verify D-Bus object registration (should be recorded from first getInstance() call)
    QString registeredPath = QDBusConnection::getLastObjectPath();
    EXPECT_EQ(registeredPath, QString("/TransientSignalStatusNotification"));

    // Verify the registered object is the instance itself
    QObject* registeredObject = QDBusConnection::getLastRegisteredObject();
    EXPECT_EQ(registeredObject, testInstance);
}

/**************************************************************************************************
* Unit Test functions for TransientSignalStatusNotifierImpl::onTransientSignalStatusChanged()
*
* onTransientSignalStatusChanged():
*       This public slot receives transient signal status change notifications and emits
*       the transientSignalStatusChanged signal to notify D-Bus clients of status changes.
**************************************************************************************************/

/**
* @Test Case Number: 3
* @brief: Test onTransientSignalStatusChanged() slot functionality - positive test case
* @details: Verify that calling the slot with a state parameter properly emits the
*          transientSignalStatusChanged signal with the correct parameter.
* @param[in]    :  const QString &state - The new transient signal status state
* @return       :  None
**/
TEST_F(TransientSignalStatusNotifierImplTest, OnTransientSignalStatusChanged_SlotEmitsSignal_SuccessTestPositive)
{
    // Arrange - Get instance 
    ASSERT_NE(this->instance, nullptr);

    // CRITICAL: Disconnect all previous connections to avoid signal accumulation
    QObject::disconnect(this->instance, &TransientSignalStatusNotifierImpl::transientSignalStatusChanged, nullptr, nullptr);

    // Reset capture AFTER disconnecting
    signalCapture->reset();

    // Connect the signal to our capture function
    QObject::connect(this->instance, &TransientSignalStatusNotifierImpl::transientSignalStatusChanged,
                    [this](const QString &state) {
                        this->signalCapture->captureTransientSignalStatusChanged(state);
                    });

    // Act - Call the slot with test state
    this->instance->onTransientSignalStatusChanged(TEST_TRANSIENT_SIGNAL_STATE);

    // Assert - Verify signal was emitted with correct parameter
    EXPECT_EQ(signalCapture->getSignalCount(), 1);
    EXPECT_EQ(signalCapture->getLastSignalParameter(), QString(TEST_TRANSIENT_SIGNAL_STATE));
}

/**
* @Test Case Number: 4
* @brief: Test onTransientSignalStatusChanged() slot with multiple calls - positive test case
* @details: Verify that multiple calls to the slot result in multiple signal emissions
*          with the correct parameters for each call.
* @param[in]    :  const QString &state - The new transient signal status state
* @return       :  None
**/
TEST_F(TransientSignalStatusNotifierImplTest, OnTransientSignalStatusChanged_MultipleCallsEmitMultipleSignals_SuccessTestPositive)
{
    // Arrange - Get instance
    ASSERT_NE(this->instance, nullptr);

    // CRITICAL: Disconnect all previous connections to avoid signal accumulation
    QObject::disconnect(this->instance, &TransientSignalStatusNotifierImpl::transientSignalStatusChanged, nullptr, nullptr);

    // Reset capture AFTER disconnecting previous connections
    this->signalCapture->reset();

    // Connect fresh signal connection for this test
    QObject::connect(this->instance, &TransientSignalStatusNotifierImpl::transientSignalStatusChanged,
                    [this](const QString &state) {
                        this->signalCapture->captureTransientSignalStatusChanged(state);
                    });

    // Act - Call the slot multiple times with different states
    this->instance->onTransientSignalStatusChanged(TEST_TRANSIENT_SIGNAL_STATE);
    this->instance->onTransientSignalStatusChanged(TEST_TRANSIENT_SIGNAL_STATE_UPDATED);
    this->instance->onTransientSignalStatusChanged(TEST_TRANSIENT_SIGNAL_STATE);

    // Assert - Verify all signals were emitted
    EXPECT_EQ(signalCapture->getSignalCount(), 3);
    
    // The last parameter should be the last state passed
    EXPECT_EQ(signalCapture->getLastSignalParameter(), QString(TEST_TRANSIENT_SIGNAL_STATE));
}

/**
* @Test Case Number: 5
* @brief: Test onTransientSignalStatusChanged() slot with empty string - positive test case
* @details: Verify that the slot can handle empty string parameters and still emits
*          the signal correctly.
* @param[in]    :  const QString &state - Empty string
* @return       :  None
**/
TEST_F(TransientSignalStatusNotifierImplTest, OnTransientSignalStatusChanged_EmptyStringParameter_SuccessTestPositive)
{
    // Arrange - Get instance 
    ASSERT_NE(this->instance, nullptr);

    // CRITICAL: Disconnect all previous connections to avoid signal accumulation
    QObject::disconnect(this->instance, &TransientSignalStatusNotifierImpl::transientSignalStatusChanged, nullptr, nullptr);

    // Reset capture AFTER disconnecting previous connections
    this->signalCapture->reset();

    QObject::connect(this->instance, &TransientSignalStatusNotifierImpl::transientSignalStatusChanged,
                    [this](const QString &state) {
                        this->signalCapture->captureTransientSignalStatusChanged(state);
                    });

    // Act - Call the slot with empty string
    this->instance->onTransientSignalStatusChanged("");

    // Assert - Verify signal was emitted with empty parameter
    EXPECT_EQ(signalCapture->getSignalCount(), 1);
    EXPECT_EQ(signalCapture->getLastSignalParameter(), QString(""));
}

/**************************************************************************************************
* Unit Test functions for TransientSignalStatusNotifierImpl signal emission
*
* transientSignalStatusChanged signal:
*       This signal is emitted when the transient signal status changes and should be
*       properly connected to the D-Bus adaptor for external notification.
**************************************************************************************************/

/**
* @Test Case Number: 6
* @brief: Test transientSignalStatusChanged signal emission - positive test case
* @details: Verify that the transientSignalStatusChanged signal can be connected to
*          external receivers and emits with the correct signature.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(TransientSignalStatusNotifierImplTest, TransientSignalStatusChangedSignal_SignalConnection_SuccessTestPositive)
{
    // Arrange - Get instance
    ASSERT_NE(this->instance, nullptr);

    // Create another signal capture for direct signal connection testing
    SimpleSignalCapture directCapture;

    // Connect directly to the signal
    QObject::connect(this->instance, &TransientSignalStatusNotifierImpl::transientSignalStatusChanged,
                    [&directCapture](const QString &state) {
                        directCapture.captureTransientSignalStatusChanged(state);
                    });

    // Act - Emit signal through the slot (which should trigger the signal)
    this->instance->onTransientSignalStatusChanged(TEST_TRANSIENT_SIGNAL_STATE_UPDATED);

    // Assert - Verify the signal was received
    EXPECT_EQ(directCapture.getSignalCount(), 1);
    EXPECT_EQ(directCapture.getLastSignalParameter(), QString(TEST_TRANSIENT_SIGNAL_STATE_UPDATED));
}

/**************************************************************************************************
* Unit Test functions for TransientSignalStatusNotifierImpl class integrity
*
* Class integrity tests:
*       These tests verify the overall behavior and integrity of the class including
*       Q_OBJECT inheritance, signal/slot mechanism, and proper cleanup.
**************************************************************************************************/

/**
* @Test Case Number: 7
* @brief: Test class inheritance and Q_OBJECT functionality - positive test case  
* @details: Verify that the class properly inherits from QObject and supports
*          Qt's meta-object system for signals and slots.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(TransientSignalStatusNotifierImplTest, ClassIntegrity_QObjectInheritance_SuccessTestPositive)
{
    // Arrange & Act - Get instance
    
    // Assert - Verify instance is valid and inherits from QObject
    ASSERT_NE(this->instance, nullptr);
    
    // Test that we can cast to QObject (inheritance check)
    QObject* qobjectPtr = qobject_cast<QObject*>(this->instance);
    EXPECT_NE(qobjectPtr, nullptr);
    
    // Verify the class name is correct
    const char* className = this->instance->metaObject()->className();
    EXPECT_STREQ(className, "TransientSignalStatusNotifierImpl");
}

/**
* @Test Case Number: 8
* @brief: Test signal disconnection behavior - positive test case
* @details: Verify that signals can be properly disconnected and no longer emit
*          to disconnected receivers.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(TransientSignalStatusNotifierImplTest, SignalDisconnection_DisconnectedSignalsNotReceived_SuccessTestPositive)
{
    // Arrange - Get instance 
    ASSERT_NE(this->instance, nullptr);

    // CRITICAL: Disconnect all previous connections to avoid signal accumulation
    QObject::disconnect(this->instance, &TransientSignalStatusNotifierImpl::transientSignalStatusChanged, nullptr, nullptr);

    // Reset capture AFTER disconnecting previous connections
    this->signalCapture->reset();

    QMetaObject::Connection connection = QObject::connect(this->instance, 
                                                         &TransientSignalStatusNotifierImpl::transientSignalStatusChanged,
                                                         [this](const QString &state) {
                                                             this->signalCapture->captureTransientSignalStatusChanged(state);
                                                         });

    // Act - Emit signal, then disconnect, then emit again
    this->instance->onTransientSignalStatusChanged(TEST_TRANSIENT_SIGNAL_STATE);
    
    // Verify first emission was received
    EXPECT_EQ(signalCapture->getSignalCount(), 1);
    
    // Disconnect the signal
    QObject::disconnect(connection);
    
    // Reset capture and emit again
    this->signalCapture->reset();
    this->instance->onTransientSignalStatusChanged(TEST_TRANSIENT_SIGNAL_STATE_UPDATED);

    // Assert - Second emission should not be received after disconnection
    EXPECT_EQ(signalCapture->getSignalCount(), 0);
    EXPECT_EQ(signalCapture->getLastSignalParameter(), QString(""));
}
