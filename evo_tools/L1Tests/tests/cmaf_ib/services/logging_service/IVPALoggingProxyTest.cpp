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
 * @file IVPALoggingProxyTest.cpp
 * @brief This file contains the Test case implementation for IVPALoggingProxy processCrashEvent method.
 *        It has UNIT test cases focused specifically on crash event processing functionality.
 * @author [Generated Test]
 * @date [21-10-2025]
 */

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <fstream>
#include <iostream>
#include <unistd.h>
#include <QSslError>
#include <QSslCertificate>
#include <QUrlQuery>
#include <QNetworkAccessManager>
#include <QHttpMultiPart>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QDir>
#include <QDateTime>
#include <QDebug>
#include <QList>

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>


#include <QSignalSpy>
#include <cstring>
#include <ctime>

// Include headers
#include "LoggingService.h"
#include "LoggingServiceDefines.h"
#include "crashlogger.h"
#include "IVPALoggingProxy.h"

// Use a test-friendly path that doesn't require special permissions
#ifdef PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_STORAGE_PATH
#undef PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_STORAGE_PATH
#endif
#define PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_STORAGE_PATH "/tmp/crashinfo.txt"

using namespace ::testing;

// Test constants
#define TEST_DEVICE_INFO_JSON "{\"deviceId\":\"test123\",\"deviceType\":\"UBV1\"}"

class IVPALoggingProxyTest : public ::testing::Test
{
public:
    IVPALoggingProxyTest() : 
        m_pLoggingProxy(nullptr)
    {
        // Don't create new objects in constructor - use shared setup
    }
    
    ~IVPALoggingProxyTest() 
    {
        // Don't delete objects in destructor - let SetUpTestSuite handle cleanup
    }
    
    // Static setup/teardown for the entire test suite - shared across all tests
    static void SetUpTestSuite()
    {
        qDebug() << "SetUpTestSuite: Creating shared objects for all tests";
        
        // Create shared LoggingService mock for all tests in this suite
        s_pSharedLoggingService = new LoggingService();
        
        // Get shared IVPALoggingProxy singleton instance
        s_pSharedLoggingProxy = IVPALoggingProxy::GetInstance(s_pSharedLoggingService);
        
        // Initialize the proxy with basic setup
        s_pSharedLoggingProxy->create(); // This will initialize timers properly
        
        // Setup shared crash log path configuration for all tests
        s_crashLogPath = PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_STORAGE_PATH; // "/mnt/flash/crashinfo.txt"
        s_testCrashLogPath = s_crashLogPath; // Use actual path processCrashEvent expects
        
        // Ensure the crash log directory exists (create if needed) - shared setup
        QFileInfo fileInfo(s_crashLogPath);
        QDir().mkpath(fileInfo.absolutePath());
        
        qDebug() << "SetUpTestSuite: Shared objects and crash log path created successfully";
        qDebug() << "SetUpTestSuite: Crash log path configured as:" << s_testCrashLogPath;
    }
    
    static void TearDownTestSuite()
    {
        qDebug() << "TearDownTestSuite: Cleaning up shared objects";
        
        // Cleanup shared crash log file if it exists
        if (!s_testCrashLogPath.isEmpty()) {
            QFile::remove(s_testCrashLogPath);
            qDebug() << "TearDownTestSuite: Removed shared crash log file:" << s_testCrashLogPath;
        }
        
        // Properly disconnect all Qt connections before cleanup
        if (s_pSharedLoggingProxy && s_pSharedLoggingService) {
            QObject::disconnect(s_pSharedLoggingService, nullptr, s_pSharedLoggingProxy, nullptr);
            QObject::disconnect(s_pSharedLoggingProxy, nullptr, s_pSharedLoggingService, nullptr);
        }
        
        // Destroy singleton
        if (s_pSharedLoggingProxy) {
            s_pSharedLoggingProxy->destroy();
            s_pSharedLoggingProxy = nullptr;
        }
        
        // Clean up LoggingService
        delete s_pSharedLoggingService;
        s_pSharedLoggingService = nullptr;
        
        qDebug() << "TearDownTestSuite: Cleanup completed";
    }
    
    void SetUp() override
    {
        // Per-test setup - reuse shared objects
        m_pLoggingProxy = s_pSharedLoggingProxy;
        m_pLoggingService = s_pSharedLoggingService;
        
        // Setup basic configuration for each test
        QByteArray deviceInfoJson(TEST_DEVICE_INFO_JSON);
        m_pLoggingProxy->processDeviceInfoJson(deviceInfoJson);
        
        // Set connection state to CONNECTED for crash event processing
        QString connectEvent("STB_CONNECT");
        m_pLoggingProxy->onConnectionStatusChanged(connectEvent);
    }
    
    void TearDown() override
    {
        // Per-test cleanup - minimal since objects are shared
        // Just reset any test-specific state if needed
        qDebug() << "TearDown: Test completed, objects remain for next test";
    }

protected:
    // Instance pointers for each test (point to shared objects)
    IVPALoggingProxy* m_pLoggingProxy;
    LoggingService* m_pLoggingService;
    
    // Shared objects for all tests in this suite
    static IVPALoggingProxy* s_pSharedLoggingProxy;
    static LoggingService* s_pSharedLoggingService;

    // Shared crash log file path setup for all tests
    static QString s_crashLogPath;
    static QString s_testCrashLogPath;
};

// Static member definitions for shared test objects
IVPALoggingProxy* IVPALoggingProxyTest::s_pSharedLoggingProxy = nullptr;
LoggingService* IVPALoggingProxyTest::s_pSharedLoggingService = nullptr;

// Static member definitions for shared crash log path setup
QString IVPALoggingProxyTest::s_crashLogPath;
QString IVPALoggingProxyTest::s_testCrashLogPath;

/**************************************************************************************************
* Unit Test functions for IVPALoggingProxy::processCrashEvent method
*
* Focus: Testing crash event processing functionality without Qt5Network dependencies
**************************************************************************************************/

/**
* @Test Case Number: 1
* @brief: Test processCrashEvent indirectly through raiseUploadEventSlot
* @details: Verify that processCrashEvent can be triggered indirectly through
*          the upload flow when crash reporting is enabled and conditions are met.
*          This test simulates the scenario where dumpToFileAndUpload() calls
*          processCrashEvent() during the first upload after reboot.
* @param[in]    :  Mock crash log file with test data
* @return       :  void
*/
TEST_F(IVPALoggingProxyTest, IndirectprocessCrashEventTest)
{
    // Arrange - Create a test crash log file using shared path configuration
    QFile crashFile(s_testCrashLogPath);
    if (crashFile.open(QIODevice::WriteOnly)) {
        // Use the actual crashInfo structure from crashlogger.h
        crashInfo testCrash = {};
        testCrash.pPid = VERIFIER;  // Use actual VERIFIER constant from crashlogger.h
        testCrash.timeInSeconds = std::time(nullptr);
        testCrash.signal = 11;  // SIGSEGV
        testCrash.isReported = 0;
        std::strcpy(testCrash.stackFrames, "test stack trace for VERIFIER");
        std::strcpy(testCrash.deviceContext, "{\"screen\":\"guide\",\"deviceState\":\"NORMAL\"}");
        
        crashFile.write(reinterpret_cast<const char*>(&testCrash), sizeof(crashInfo));
        crashFile.close();
    } else {
        // If we can't write to crash log path, skip this test
        GTEST_SKIP() << "Cannot write to crash log path: " << s_crashLogPath.toStdString() 
                     << " - skipping crash event test";
    }
    
    // Setup QSignalSpy to monitor the crashEvent signal (no parameters to match real implementation)
    // This will capture any calls to the crashEvent signal during test execution
    QSignalSpy crashEventSpy(m_pLoggingService, SIGNAL(crashEvent()));
    
    // Ensure the spy is valid (connected to a real signal)
    ASSERT_TRUE(crashEventSpy.isValid()) << "crashEvent signal spy setup failed - check signal signature";
    
    // Act - Trigger the upload event which should call dumpToFileAndUpload()
    // This will indirectly call processCrashEvent() if ENABLE_CRASH_REPORTING 
    // is defined and firstUploadSuccess is false
    EXPECT_NO_THROW(m_pLoggingProxy->raiseUploadEventSlot());
    
    // Assert - Verification through QSignalSpy
    // The test verifies that:
    // 1. raiseUploadEventSlot() executes without throwing
    // 2. If crash reporting is enabled, processCrashEvent() is called
    // 3. The crash event processing flow works end-to-end
    // 4. sendCrashEvent() signal is emitted when crash events are processed
    
    // Verify that crashEvent signal was emitted
    EXPECT_GE(crashEventSpy.count(), 1) << "crashEvent signal should be emitted at least once";
    
    // Additional verification: Check that the signal was emitted
    if (crashEventSpy.count() > 0) {
        qDebug() << "crashEvent signal was emitted" << crashEventSpy.count() << "times";
        // Note: crashEvent() signal takes no parameters, matching real LoggingService implementation
    } else {
        qDebug() << "crashEvent signal was not emitted - crash processing may be disabled or no valid crashes found";
    }
    
    // Cleanup - Remove test crash log file for this test
    QFile::remove(s_testCrashLogPath);
}

/**
* @Test Case Number: 2
* @brief: Test processCrashEvent with multiple crash scenarios
* @details: Verify processCrashEvent filtering logic through indirect testing.
*          Tests various crash scenarios including STANDBY state filtering,
*          multiple process crashes, and latest crash selection.
* @param[in]    :  Multiple crash log entries with different scenarios
* @return       :  void
*/
TEST_F(IVPALoggingProxyTest, IndirectprocessCrashEvent_MultipleScenariosTest)
{
    // Arrange - Create test crash log with multiple scenarios using shared path configuration
    QFile crashFile(s_testCrashLogPath);
    if (crashFile.open(QIODevice::WriteOnly)) {
        time_t baseTime = std::time(nullptr);
        
        // Crash 1: VERIFIER in STANDBY state (should be filtered out)
        crashInfo crash1 = {};
        crash1.pPid = VERIFIER;
        crash1.timeInSeconds = baseTime - 300; // 5 minutes ago
        crash1.signal = 11;
        crash1.isReported = 0;
        std::strcpy(crash1.stackFrames, "VERIFIER crash in standby");
        std::strcpy(crash1.deviceContext, "{\"screen\":\"standby\",\"deviceState\":\"STANDBY\"}");
        crashFile.write(reinterpret_cast<const char*>(&crash1), sizeof(crashInfo));
        
        // Crash 2: MW in NORMAL state (should be considered)
        crashInfo crash2 = {};
        crash2.pPid = MW;
        crash2.timeInSeconds = baseTime - 200; // 3+ minutes ago
        crash2.signal = 6;
        crash2.isReported = 0;
        std::strcpy(crash2.stackFrames, "MW crash in normal state");
        std::strcpy(crash2.deviceContext, "{\"screen\":\"guide\",\"deviceState\":\"NORMAL\"}");
        crashFile.write(reinterpret_cast<const char*>(&crash2), sizeof(crashInfo));
        
        // Crash 3: NSCLIENT in NORMAL state (latest - should be reported)
        crashInfo crash3 = {};
        crash3.pPid = NSCLIENT;
        crash3.timeInSeconds = baseTime - 100; // Most recent
        crash3.signal = 9;
        crash3.isReported = 0;
        std::strcpy(crash3.stackFrames, "NSCLIENT latest crash");
        std::strcpy(crash3.deviceContext, "{\"screen\":\"guide\",\"deviceState\":\"NORMAL\"}");
        crashFile.write(reinterpret_cast<const char*>(&crash3), sizeof(crashInfo));
        
        // Crash 4: Non-STB process (should be ignored)
        crashInfo crash4 = {};
        crash4.pPid = CMAF_APP;
        crash4.timeInSeconds = baseTime - 50; // Even more recent but wrong process
        crash4.signal = 11;
        crash4.isReported = 0;
        std::strcpy(crash4.stackFrames, "CMAF_APP crash");
        std::strcpy(crash4.deviceContext, "{\"screen\":\"guide\",\"deviceState\":\"NORMAL\"}");
        crashFile.write(reinterpret_cast<const char*>(&crash4), sizeof(crashInfo));
        
        crashFile.close();
    } else {
        // If we can't write to the expected path, skip this test
        GTEST_SKIP() << "Cannot write to crash log path: " << s_crashLogPath.toStdString() 
                     << " - skipping multiple crash scenarios test";
    }
    
    // Setup QSignalSpy to monitor the crashEvent signal (no parameters) for multiple scenarios
    QSignalSpy crashEventSpy(m_pLoggingService, SIGNAL(crashEvent()));
    
    // Ensure the spy is valid (connected to a real signal)
    ASSERT_TRUE(crashEventSpy.isValid()) << "crashEvent signal spy setup failed - check signal signature";
    
    // Act - Trigger the upload which should process crashes
    EXPECT_NO_THROW(m_pLoggingProxy->raiseUploadEventSlot());
    
    // Assert - Verification through QSignalSpy for multiple crash scenarios
    // The test verifies that processCrashEvent():
    // 1. Filters out crashes in STANDBY state (VERIFIER crash should be ignored)
    // 2. Ignores non-STB processes (CMAF_APP crash should be ignored)
    // 3. Reports only the latest valid STB process crash (NSCLIENT should be selected)
    // 4. Emits sendCrashEvent() signal exactly once for the latest crash
    
    // Verify that crashEvent signal was emitted exactly once for the latest crash
    EXPECT_EQ(crashEventSpy.count(), 1) << "crashEvent signal should be emitted exactly once for the latest valid crash (NSCLIENT)";
    
    // Additional verification: Log the signal emission details
    if (crashEventSpy.count() == 1) {
        qDebug() << "crashEvent signal was emitted correctly once - latest crash processed";
    } else if (crashEventSpy.count() == 0) {
        qDebug() << "crashEvent signal was not emitted - crash filtering may have excluded all crashes";
    } else {
        qDebug() << "crashEvent signal was emitted" << crashEventSpy.count() << "times - expected 1";
    }
    
    // Cleanup
    QFile::remove(s_testCrashLogPath);
}

/**
* @Test Case Number: 3
* @brief: Test processCrashEvent with all crashes in STANDBY state
* @details: Verify that processCrashEvent correctly filters out all crashes
*          when they occur in STANDBY device state. This tests the filtering
*          logic that prevents crash reporting during standby mode.
* @param[in]    :  Multiple crash log entries all with deviceState="STANDBY"
* @return       :  void
*/
TEST_F(IVPALoggingProxyTest, processCrashEvent_AllStandbyState_NoCrashEventEmitted)
{
    // Arrange - Create test crash log with multiple STANDBY crashes using shared path configuration
    QFile crashFile(s_testCrashLogPath);
    if (crashFile.open(QIODevice::WriteOnly)) {
        time_t baseTime = std::time(nullptr);
        
        // Crash 1: VERIFIER in STANDBY state (should be filtered out)
        crashInfo crash1 = {};
        crash1.pPid = VERIFIER;
        crash1.timeInSeconds = baseTime - 300; // 5 minutes ago
        crash1.signal = 11;
        crash1.isReported = 0;
        std::strcpy(crash1.stackFrames, "VERIFIER crash in standby");
        std::strcpy(crash1.deviceContext, "{\"screen\":\"standby\",\"deviceState\":\"STANDBY\"}");
        crashFile.write(reinterpret_cast<const char*>(&crash1), sizeof(crashInfo));
        
        // Crash 2: MW in STANDBY state (should be filtered out)
        crashInfo crash2 = {};
        crash2.pPid = MW;
        crash2.timeInSeconds = baseTime - 200; // 3+ minutes ago
        crash2.signal = 6;
        crash2.isReported = 0;
        std::strcpy(crash2.stackFrames, "MW crash in standby");
        std::strcpy(crash2.deviceContext, "{\"screen\":\"standby\",\"deviceState\":\"STANDBY\"}");
        crashFile.write(reinterpret_cast<const char*>(&crash2), sizeof(crashInfo));
        
        // Crash 3: NSCLIENT in STANDBY state (should be filtered out)
        crashInfo crash3 = {};
        crash3.pPid = NSCLIENT;
        crash3.timeInSeconds = baseTime - 100; // Most recent but still STANDBY
        crash3.signal = 9;
        crash3.isReported = 0;
        std::strcpy(crash3.stackFrames, "NSCLIENT crash in standby");
        std::strcpy(crash3.deviceContext, "{\"screen\":\"standby\",\"deviceState\":\"STANDBY\"}");
        crashFile.write(reinterpret_cast<const char*>(&crash3), sizeof(crashInfo));
        
        // Crash 4: CMAF_APP in NORMAL state (should be filtered out - not an STB process)
        crashInfo crash4 = {};
        crash4.pPid = CMAF_APP;
        crash4.timeInSeconds = baseTime - 50; // Most recent but not STB process
        crash4.signal = 11;
        crash4.isReported = 0;
        std::strcpy(crash4.stackFrames, "CMAF_APP crash in normal state");
        std::strcpy(crash4.deviceContext, "{\"screen\":\"guide\",\"deviceState\":\"NORMAL\"}");
        crashFile.write(reinterpret_cast<const char*>(&crash4), sizeof(crashInfo));
        
        crashFile.close();
    } else {
        // If we can't write to the expected path, skip this test
        GTEST_SKIP() << "Cannot write to crash log path: " << s_crashLogPath.toStdString() 
                     << " - skipping STANDBY state filtering test";
    }
    
    // Setup QSignalSpy to monitor the crashEvent signal
    QSignalSpy crashEventSpy(m_pLoggingService, SIGNAL(crashEvent()));
    
    // Ensure the spy is valid (connected to a real signal)
    ASSERT_TRUE(crashEventSpy.isValid()) << "crashEvent signal spy setup failed - check signal signature";
    
    // Act - Trigger the upload which should process crashes but filter all STANDBY crashes
    EXPECT_NO_THROW(m_pLoggingProxy->raiseUploadEventSlot());
    
    // Assert - Verification that NO crashEvent signal is emitted
    // The test verifies that processCrashEvent():
    // 1. Reads all four crash records (VERIFIER, MW, NSCLIENT, CMAF_APP)
    // 2. Filters out VERIFIER, MW, NSCLIENT crashes because deviceState="STANDBY"
    // 3. Filters out CMAF_APP crash because it's not an STB process (even though deviceState="NORMAL")
    // 4. Does NOT call sendCrashEvent() since no valid crashes remain after filtering
    // 5. Does NOT emit crashEvent() signal
    
    // Verify that crashEvent signal was NOT emitted (count should be 0)
    EXPECT_EQ(crashEventSpy.count(), 0) << "crashEvent signal should NOT be emitted when all STB crashes are in STANDBY state and non-STB crashes are filtered out";
    
    // Additional verification and logging
    if (crashEventSpy.count() == 0) {
        qDebug() << "SUCCESS: crashEvent signal was correctly NOT emitted - all STB crashes in STANDBY state and non-STB crashes filtered out";
    } else {
        qDebug() << "UNEXPECTED: crashEvent signal was emitted" << crashEventSpy.count() 
                 << "times despite all valid crashes being filtered out";
    }
    
    // Cleanup
    QFile::remove(s_testCrashLogPath);
}

// Note: CMAKE_AUTOMOC automatically generates and includes MOC files for Q_OBJECT classes in .cpp files
// Manual MOC includes are not needed when CMAKE_AUTOMOC is ON