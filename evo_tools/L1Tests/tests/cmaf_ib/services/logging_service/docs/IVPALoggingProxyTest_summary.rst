.. _ivpaloggingproxytest_summary:

===========================================================
IVPA Logging Proxy Crash Event L1 Test Cases Summary
===========================================================

Component Under Test
--------------------

**Source File:** ``cmaf/logging_service/src/IVPALoggingProxy.cpp``

**Function:** ``processCrashEvent()``

**Purpose:** This function processes crash events from the crash logger file, filters crashes based on device state and process type, identifies the latest valid crash, and emits crash event notifications for analytics reporting. It implements critical crash filtering logic to prevent false positives during standby mode and ensures only relevant STB process crashes are reported.

Test Suite Overview
-------------------

This comprehensive test suite validates ``IVPALoggingProxy`` crash event processing functionality through indirect testing (via upload flow). The tests focus on:

* **Crash Event Processing:** End-to-end crash event flow through upload mechanism
* **STANDBY Filtering:** Crash filtering based on deviceState="STANDBY" condition
* **Process Filtering:** STB process validation (VERIFIER, MW, NSCLIENT) vs non-STB processes
* **Latest Crash Selection:** Temporal filtering to identify most recent valid crash
* **Signal Emission:** Verification of crashEvent() signal emission to LoggingService
* **Multi-Scenario Handling:** Multiple crash records with different states and processes
* **File I/O Operations:** Crash log file reading and crash record parsing
* **Qt Signal/Slot Integration:** QSignalSpy validation of crash event propagation

Test Cases Summary
------------------

The following table provides a detailed summary of all test cases implemented for crash event processing:

.. list-table::
   :widths: 5 40 45 10
   :header-rows: 1

   * - No.
     - Test Case Name
     - Test Scenario
     - Type
   * - 1
     - ``IndirectprocessCrashEventTest``
     - Verify processCrashEvent can be triggered indirectly through raiseUploadEventSlot() when crash reporting is enabled. Creates test crash log file with VERIFIER process crash (signal=11/SIGSEGV, deviceState=NORMAL, screen=guide). Tests that: crash log file is read successfully, crash event is processed, crashEvent() signal is emitted (verified via QSignalSpy), and end-to-end flow works without exceptions. Uses actual crashInfo structure from crashlogger.h with realistic crash data including stack trace and device context JSON.
     - Positive
   * - 2
     - ``IndirectprocessCrashEvent_MultipleScenariosTest``
     - Verify processCrashEvent filtering logic with multiple crash scenarios in single crash log file. Creates 4 crash records: (1) VERIFIER in STANDBY state at baseTime-300s → filtered out, (2) MW in NORMAL state at baseTime-200s → considered but not latest, (3) NSCLIENT in NORMAL state at baseTime-100s → latest valid crash (should be reported), (4) CMAF_APP (non-STB process) at baseTime-50s → ignored despite being most recent. Tests that: STANDBY crashes are filtered, non-STB processes are ignored, latest valid STB crash is selected, crashEvent() signal emitted exactly once for NSCLIENT crash. Validates temporal ordering and process filtering.
     - Positive
   * - 3
     - ``processCrashEvent_AllStandbyState_NoCrashEventEmitted``
     - Verify correct filtering when ALL crashes occur in STANDBY device state. Creates 4 crash records: (1) VERIFIER in STANDBY at baseTime-300s, (2) MW in STANDBY at baseTime-200s, (3) NSCLIENT in STANDBY at baseTime-100s, (4) CMAF_APP in NORMAL at baseTime-50s (non-STB process). Tests that: all STB process crashes filtered due to STANDBY state, CMAF_APP filtered as non-STB process, NO crashEvent() signal emitted (QSignalSpy count=0), raiseUploadEventSlot() completes without error. Validates that crash reporting is suppressed during standby mode transitions.
     - Negative

Test Coverage Analysis
----------------------

**processCrashEvent Functionality Coverage:**
   - Crash log file reading (crashinfo.txt): ✓
   - crashInfo structure parsing: ✓
   - Device state filtering (STANDBY vs NORMAL): ✓
   - STB process validation (VERIFIER, MW, NSCLIENT): ✓
   - Non-STB process filtering (CMAF_APP): ✓
   - Latest crash temporal selection: ✓
   - crashEvent() signal emission: ✓
   - Upload flow integration (raiseUploadEventSlot): ✓

**Crash Filtering Logic Coverage:**
   - STANDBY state filtering: ✓
   - NORMAL state processing: ✓
   - Process type validation: ✓
   - Timestamp-based latest selection: ✓
   - Multiple crash scenarios: ✓
   - All crashes filtered (no emission): ✓

**Qt Integration Coverage:**
   - QSignalSpy for signal verification: ✓
   - Signal emission counting: ✓
   - Signal/slot connection validation: ✓

**Scenario Coverage:**
   - Single valid crash: 1 test case
   - Multiple crash scenarios: 1 test case
   - All crashes filtered: 1 test case
   - Total test cases: **3**

Implementation Details
----------------------

**Test Class Structure:**

.. code-block:: cpp

   class IVPALoggingProxyTest : public ::testing::Test
   {
   public:
       static void SetUpTestSuite()
       {
           // Create shared LoggingService instance
           s_pSharedLoggingService = new LoggingService();
           
           // Get singleton IVPALoggingProxy instance
           s_pSharedLoggingProxy = IVPALoggingProxy::GetInstance(s_pSharedLoggingService);
           
           // Initialize proxy with timers
           s_pSharedLoggingProxy->create();
           
           // Configure crash log path
           s_crashLogPath = PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_STORAGE_PATH;
           s_testCrashLogPath = s_crashLogPath;
           
           // Ensure crash log directory exists
           QFileInfo fileInfo(s_crashLogPath);
           QDir().mkpath(fileInfo.absolutePath());
       }
       
       void SetUp() override
       {
           // Reuse shared objects
           m_pLoggingProxy = s_pSharedLoggingProxy;
           m_pLoggingService = s_pSharedLoggingService;
           
           // Setup device info for each test
           QByteArray deviceInfoJson(TEST_DEVICE_INFO_JSON);
           m_pLoggingProxy->processDeviceInfoJson(deviceInfoJson);
           
           // Set connection state to CONNECTED
           QString connectEvent("STB_CONNECT");
           m_pLoggingProxy->onConnectionStatusChanged(connectEvent);
       }
   };

**Crash Log File Structure:**

.. code-block:: cpp

   // crashInfo structure from crashlogger.h
   crashInfo testCrash = {};
   testCrash.pPid = VERIFIER;  // Process ID (VERIFIER, MW, NSCLIENT, CMAF_APP)
   testCrash.timeInSeconds = std::time(nullptr);  // Unix timestamp
   testCrash.signal = 11;  // Signal number (e.g., 11=SIGSEGV)
   testCrash.isReported = 0;  // Report flag
   std::strcpy(testCrash.stackFrames, "test stack trace");
   std::strcpy(testCrash.deviceContext, "{\"screen\":\"guide\",\"deviceState\":\"NORMAL\"}");

**QSignalSpy Usage Pattern:**

.. code-block:: cpp

   // Setup signal spy to monitor crashEvent() signal (no parameters)
   QSignalSpy crashEventSpy(m_pLoggingService, SIGNAL(crashEvent()));
   
   // Ensure spy is valid
   ASSERT_TRUE(crashEventSpy.isValid()) 
       << "crashEvent signal spy setup failed - check signal signature";
   
   // Trigger crash processing
   m_pLoggingProxy->raiseUploadEventSlot();
   
   // Verify signal emission
   EXPECT_GE(crashEventSpy.count(), 1) 
       << "crashEvent signal should be emitted at least once";

**Crash Filtering Logic:**

The processCrashEvent() function implements multi-stage filtering:

1. **Device State Filter:** Excludes crashes where ``deviceContext`` contains ``"deviceState":"STANDBY"``
2. **Process Type Filter:** Includes only STB processes (VERIFIER, MW, NSCLIENT), excludes non-STB processes (CMAF_APP, etc.)
3. **Temporal Selection:** Among valid crashes, selects the one with latest ``timeInSeconds`` timestamp
4. **Signal Emission:** Emits ``crashEvent()`` signal only if at least one valid crash found after filtering

**Test Configuration:**

.. code-block:: cpp

   // Crash log path configuration
   #define PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_STORAGE_PATH "/tmp/crashinfo.txt"
   
   // Device info JSON for test setup
   #define TEST_DEVICE_INFO_JSON "{\"deviceId\":\"test123\",\"deviceType\":\"UBV1\"}"

Expected Results
----------------

All test cases are expected to:
   - **File Operations:** Successfully read/write crash log files at configured path
   - **Crash Parsing:** Correctly parse crashInfo binary structures from log file
   - **Filtering Logic:** Apply device state and process type filters accurately
   - **Temporal Selection:** Identify latest crash based on timeInSeconds comparison
   - **Signal Emission:** Emit crashEvent() signal when valid crashes found, suppress when all filtered
   - **Exception Safety:** Complete all operations without throwing exceptions
   - **Qt Integration:** QSignalSpy correctly captures signal emissions

Test Execution Notes
--------------------

- Tests use Google Test (GTest) and Google Mock (GMock) frameworks
- Tests use Qt Test utilities for signal/slot validation (QSignalSpy)
- Crash processing tested **indirectly** through raiseUploadEventSlot() upload flow
- Shared test suite pattern with static SetUpTestSuite/TearDownTestSuite
- Crash log files created at ``/tmp/crashinfo.txt`` (test-friendly path without special permissions)
- Each test creates isolated crash log file, triggers processing, verifies results, then cleans up
- Tests use ``GTEST_SKIP()`` when crash log path is not writable (graceful degradation)
- Requires Qt5::Core and Qt5::Network libraries linked
- Tests validate crash reporting functionality for analytics integration

Crash Event Processing Flow
----------------------------

The tested flow follows this sequence:

1. **Upload Trigger:** ``raiseUploadEventSlot()`` called periodically or on-demand
2. **First Upload Check:** If ``firstUploadSuccess == false`` and ``ENABLE_CRASH_REPORTING`` defined
3. **Crash Processing:** ``dumpToFileAndUpload()`` calls ``processCrashEvent()``
4. **File Reading:** Opens ``PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_STORAGE_PATH`` crash log file
5. **Record Parsing:** Reads multiple ``crashInfo`` binary records from file
6. **Filtering:** Applies STANDBY state filter and STB process filter to each record
7. **Selection:** Identifies latest valid crash by comparing ``timeInSeconds`` timestamps
8. **Reporting:** Calls ``sendCrashEvent()`` which emits ``crashEvent()`` signal to LoggingService
9. **Signal Propagation:** LoggingService receives crashEvent() and triggers analytics upload

Process Types and Filtering
----------------------------

**STB Processes (Included):**
   - ``VERIFIER`` - Verifier process
   - ``MW`` - Middleware process
   - ``NSCLIENT`` - NS Client process
   - These processes are monitored for crash reporting

**Non-STB Processes (Excluded):**
   - ``CMAF_APP`` - CMAF application process
   - Other non-STB processes excluded from crash analytics

**Device States:**
   - ``NORMAL`` - Active device state, crashes reported
   - ``STANDBY`` - Standby/sleep state, crashes filtered out (prevents false positives during power transitions)

Test Validation Strategy
-------------------------

**QSignalSpy Assertions:**
   - ``ASSERT_TRUE(crashEventSpy.isValid())`` - Ensures signal spy connected to real signal
   - ``EXPECT_GE(crashEventSpy.count(), 1)`` - Verifies at least one signal emission (valid crash)
   - ``EXPECT_EQ(crashEventSpy.count(), 1)`` - Verifies exactly one emission (latest crash only)
   - ``EXPECT_EQ(crashEventSpy.count(), 0)`` - Verifies no emission (all crashes filtered)

**Exception Safety:**
   - ``EXPECT_NO_THROW(m_pLoggingProxy->raiseUploadEventSlot())`` - Ensures no exceptions during processing

**File I/O Handling:**
   - ``GTEST_SKIP()`` used when crash log path not writable (e.g., permission issues)
   - Each test creates isolated crash log file for reproducibility
   - Cleanup performed in test body (``QFile::remove(s_testCrashLogPath)``)

Related Design Documentation
-----------------------------

- **Component:** IVPALoggingProxy - IVPA (Intel Video Platform Analytics) logging proxy
- **Feature:** Crash event reporting for STB analytics with STANDBY state filtering
- **Integration:** LoggingService signal/slot architecture for event propagation
- **Dependencies:** crashlogger.h crash info structure, Qt5 signal/slot framework

Key Test Insights
-----------------

1. **Indirect Testing Approach:** processCrashEvent() is private and tested indirectly through the public raiseUploadEventSlot() upload flow, ensuring realistic integration testing rather than isolated unit testing.

2. **STANDBY Filtering Critical:** Tests validate that crashes during STANDBY state transitions are correctly filtered to prevent false crash reports caused by normal power state changes.

3. **Process Type Validation:** Only specific STB processes (VERIFIER, MW, NSCLIENT) are monitored; crashes in other processes (e.g., CMAF_APP) are intentionally ignored to focus on core system components.

4. **Latest Crash Selection:** When multiple valid crashes exist, only the most recent (highest timeInSeconds) is reported, preventing duplicate crash analytics and focusing on the most relevant failure.

5. **Signal/Slot Architecture:** QSignalSpy validation ensures crash events propagate correctly through Qt's signal/slot mechanism from IVPALoggingProxy to LoggingService for analytics upload.

**Total Test Cases:** 3

