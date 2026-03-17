.. _convivaplatformintegrationtest_summary:

===========================================================
ConvivaPlatform Timer Lifecycle L1 Test Cases Summary
===========================================================

Component Under Test
--------------------

**Source File:** ``cmaf/logging_service/src/ConvivaPlatformIntegration.cpp``

**Functions:** 
- ``createTimer()``
- ``destroyTimer()``

**Purpose:** These functions manage multi-session heartbeat timers for Conviva analytics, supporting concurrent video and ad sessions. They handle timer creation, lifecycle management, and independent destruction using a ``QMap``-based architecture.

Test Suite Overview
-------------------

This comprehensive test suite validates ``ConvivaPlatform`` timer lifecycle management (``createTimer`` and ``destroyTimer`` methods), specifically focusing on multi-session heartbeat timer support for concurrent video and ad sessions. The tests cover:

* **Timer Creation:** Valid parameters, multiple concurrent sessions, zero init delay, large intervals
* **Callback Verification:** Timer callback invocation with correct session pointers
* **Timer Destruction:** Valid destruction, callback cessation, resource cleanup
* **Multi-Session Support:** Independent timer management for video + ad sessions
* **Error Handling:** NULL parameters, invalid pointers, double destroy scenarios
* **Qt Event Loop Integration:** QCoreApplication initialization for QTimer functionality
* **L1 Test Access:** L1_TEST_BUILD macro approach for testing private methods

Test Cases Summary
------------------

The following table provides a detailed summary of all test cases implemented for timer lifecycle management:

.. list-table::
   :widths: 5 45 40 10
   :header-rows: 1

   * - No.
     - Test Case Name
     - Test Scenario
     - Type
   * - 1
     - ``createTimer_ValidParametersTestPositive``
     - Verify timer creation with valid callback, session, init delay (100ms), and interval (500ms). Tests that createTimer returns non-NULL pointer, timer map size increases by 1, created timer exists in internal map, and QTimer is active after creation. Validates basic timer allocation, map storage, and initialization with expected values: initial map size + 1, timer exists in map = true.
     - Positive
   * - 2
     - ``createTimer_MultipleConcurrentSessionsTestPositive``
     - Verify support for multiple concurrent sessions (video + ad). Tests creation of two independent timers with different parameters (init1=100ms/interval1=500ms, init2=200ms/interval2=1000ms). Validates that both timers are different objects and both active simultaneously—critical for multi-session heartbeat support.
     - Positive
   * - 3
     - ``createTimer_ZeroInitDelayTestPositive``
     - Verify timer creation with zero initial delay (init=0). Tests that timer starts immediately with periodic interval. Validates boundary condition for init delay parameter.
     - Positive
   * - 4
     - ``createTimer_LargeIntervalValueTestPositive``
     - Verify timer creation with large interval value (3600000ms = 1 hour). Tests boundary conditions for interval parameter to ensure support for various heartbeat frequencies including hourly heartbeats.
     - Positive
   * - 5
     - ``createTimer_NullCallbackTestNegative``
     - Verify handling of NULL callback function. Tests that implementation creates timer structure but may not function properly when fired. Validates error handling for invalid callback pointer.
     - Negative
   * - 6
     - ``createTimer_NullSessionPointerTestNegative``
     - Verify timer creation with NULL session pointer. Tests that timer is created successfully with a NULL session and that the heartbeat callback is not invoked when the associated session is NULL. Validates safe handling of a NULL session context without invoking the callback.
     - Negative
   * - 7
     - ``createTimer_CallbackInvocationTestPositive``
     - Verify timer callback is invoked after initial delay. Tests actual timer firing mechanism using short delays (init=50ms, interval=100ms). Uses QTest::qWait(200ms) to allow callback execution and verifies g_callbackCount increases, confirming Qt event loop integration.
     - Positive
   * - 8
     - ``destroyTimer_ValidTimerTestPositive``
     - Verify successful destruction of valid timer with comprehensive map validation. Tests that: timer map size increases after creation, timer exists in map after creation, destroyTimer executes without exceptions, timer map size returns to initial size after destruction, and timer no longer exists in map after destruction. Validates complete cleanup with 6 assertions: map size changes (initial → initial+1 → initial), map containment verification (false → true → false).
     - Positive
   * - 9
     - ``destroyTimer_NullPointerTestNegative``
     - Verify NULL pointer handling in destroyTimer. Tests that function handles NULL gracefully without crashing, checking for NULL and returning early. Critical safety validation.
     - Negative
   * - 10
     - ``destroyTimer_MultipleTimersTestPositive``
     - Verify independent destruction of multiple timers with detailed map state tracking. Tests that: both timers added to map (size = initial+2), both timers exist in map, destroying timer1 reduces map size by 1 (initial+2 → initial+1), timer1 removed from map but timer2 remains, timer2 still active, destroying timer2 returns map to initial size, timer2 removed from map. Validates multi-session independence with 11 comprehensive assertions tracking map size transitions: initial → initial+2 → initial+1 → initial.
     - Positive
   * - 11
     - ``destroyTimer_StopsCallbacksTestPositive``
     - Verify callbacks stop immediately after timer destruction. Tests that after destroying timer, no more callbacks occur. Uses QTest::qWait before and after destroy to verify callback count doesn't increase post-destruction. Validates proper timer stoppage.
     - Positive
   * - 12
     - ``destroyTimer_InvalidPointerNotInMapTestNegative``
     - Verify handling of invalid pointer not in timer map (e.g., 0xDEADBEEF). Tests that function handles garbage pointers gracefully without crashing. Validates robustness against invalid input.
     - Negative
   * - 13
     - ``destroyTimer_DoubleDestroyTestNegative``
     - Document double destroy scenario (test commented out). Notes that destroying same timer twice is undefined behavior and should not be tested as it could crash. Caller responsibility to avoid double destroy.
     - Negative
   * - 14
     - ``createDestroyTimer_FullLifecycleTestPositive``
     - Verify complete timer lifecycle: create → use → destroy sequence. Tests timer creation, multiple callback invocations during active period (QTest::qWait(400ms) → ~2-3 callbacks), destruction, and verification that no callbacks occur post-destruction. Validates end-to-end lifecycle correctness.
     - Positive

Test Coverage Analysis
----------------------

**createTimer Function Coverage:**
   - Valid parameter scenarios: ✓
   - Multiple concurrent sessions (video + ad): ✓
   - Zero init delay boundary condition: ✓
   - Large interval boundary condition: ✓
   - NULL callback handling: ✓
   - NULL session pointer handling: ✓
   - Callback invocation verification: ✓
   - Qt event loop integration: ✓
   - Timer map size verification (increases by 1): ✓
   - Timer map containment verification: ✓

**destroyTimer Function Coverage:**
   - Valid timer destruction: ✓
   - NULL pointer handling: ✓
   - Multiple timers independence: ✓
   - Callback cessation verification: ✓
   - Invalid pointer handling: ✓
   - Resource cleanup validation: ✓
   - Timer map size verification (returns to initial): ✓
   - Timer removal from map verification: ✓
   - Multi-session map state transitions: ✓

**Multi-Session Heartbeat Coverage:**
   - Concurrent video + ad session timers: ✓
   - Independent timer destruction: ✓
   - m_heartBeatSessionTimersMap management: ✓

**Scenario Coverage:**
   - Positive test cases: 8
   - Negative test cases: 5
   - Lifecycle test cases: 1
   - Total test cases: **14**

Implementation Details
----------------------

**Test Class Structure:**

.. code-block:: cpp

   class ConvivaPlatformIntegrationTest : public ::testing::Test
   {
   public:
       static void SetUpTestSuite()
       {
           // Initialize QCoreApplication for Qt event loop
           if (!QCoreApplication::instance()) {
               static int argc = 1;
               static char* argv[] = {(char*)"ConvivaPlatformIntegrationTest", nullptr};
               s_pQApp = new QCoreApplication(argc, argv);
           }
           
           // Create shared mock instances
           s_pCCLMock = new ConvivaCCLMock();
           s_pSafecMock = new ciscosafecCommonMock();
           
           // Set up default mock behaviors
           ON_CALL(*s_pCCLMock, ccl_init(_, _, _)).WillByDefault(Return(CCL_SUCCESS));
           ON_CALL(*s_pSafecMock, strncpy_s(_, _, _, _)).WillByDefault(...);
           
           // Get singleton ConvivaPlatform instance
           s_pSharedPlatform = ConvivaPlatform::GetInstance();
       }
       
       void SetUp() override
       {
           // Per-test setup - reuse shared platform instance
           m_pPlatform = s_pSharedPlatform;
           g_callbackCount = 0;
           g_lastSessionCalled = nullptr;
           
           // Create mock session pointers
           m_pMockSession1 = reinterpret_cast<void*>(0x1000);
           m_pMockSession2 = reinterpret_cast<void*>(0x2000);
       }
   };

**L1 Test Access Pattern:**

The tests use L1_TEST_BUILD macro to access private methods and internal state:

.. code-block:: cpp

   /* ConvivaPlatformIntegration.h - L1 test access wrappers */
   #ifdef L1_TEST_BUILD
   public:
       static void* testCreateTimer(ccl_timer_callback callback, 
                                     void *session, 
                                     unsigned int init, 
                                     unsigned int interval)
       {
           return createTimer(callback, session, init, interval);
       }
       
       static void testDestroyTimer(void *handle)
       {
           destroyTimer(handle);
       }
       
       /* Test helper to get timer map size */
       int testGetTimerMapSize()
       {
           return m_heartBeatSessionTimersMap.size();
       }
       
       /* Test helper to check if timer exists in map */
       bool testTimerExistsInMap(void* ptimer)
       {
           QTimer* timer = static_cast<QTimer*>(ptimer);
           return m_heartBeatSessionTimersMap.contains(timer);
       }
   #endif

**Qt Event Loop Dependency:**

- ``QCoreApplication`` initialization is critical for ``QTimer`` functionality
- Without it, ``QTest::qWait()`` and timer signal/slot connections fail
- Initialized once in ``SetUpTestSuite()`` and shared across all tests

**Multi-Session Timer Architecture:**

.. code-block:: cpp

   struct ConvivaHeartBeatSessionTimerData {
       QTimer* timer;
       ccl_session_t* session;
       ccl_timer_callback callback;
       unsigned int interval;
   };
   
   QMap<QTimer*, ConvivaHeartBeatSessionTimerData*> m_heartBeatSessionTimersMap;

**Mocking Strategy:**

- ``ConvivaCCLMock`` – Mocks Conviva CCL SDK functions (ccl_init, ccl_cleanup, ccl_settings_create/destroy)
- ``ciscosafecCommonMock`` – Mocks SafeC library functions (strncpy_s, strnlen_s, memcpy_s)
- ``mockTimerCallback`` – Global mock function to track callback invocation count and session pointer
- Shared mock instances across all tests for efficiency

Test Assertions and Expected Values
------------------------------------

**Timer Creation Assertions (Test Case 1):**

.. code-block:: cpp

   int initialMapSize = m_pPlatform->testGetTimerMapSize();
   void* timerPtr = ConvivaPlatform::testCreateTimer(callback, session, init, interval);
   
   ASSERT_NE(timerPtr, nullptr);                                    // Expected: non-NULL pointer
   EXPECT_EQ(m_pPlatform->testGetTimerMapSize(), initialMapSize + 1);  // Expected: map size + 1
   EXPECT_TRUE(m_pPlatform->testTimerExistsInMap(timerPtr));        // Expected: timer in map = true
   EXPECT_TRUE(timer->isActive());                                  // Expected: timer active = true

**Timer Destruction Assertions (Test Case 8):**

.. code-block:: cpp

   // After creation:
   EXPECT_EQ(m_pPlatform->testGetTimerMapSize(), initialMapSize + 1);  // Expected: initial + 1
   EXPECT_TRUE(m_pPlatform->testTimerExistsInMap(timerPtr));        // Expected: exists = true
   
   // Destroy timer:
   EXPECT_NO_THROW(ConvivaPlatform::testDestroyTimer(timerPtr));    // Expected: no exceptions
   
   // After destruction:
   EXPECT_EQ(m_pPlatform->testGetTimerMapSize(), initialMapSize);   // Expected: returns to initial
   EXPECT_FALSE(m_pPlatform->testTimerExistsInMap(timerPtr));       // Expected: exists = false

**Multi-Timer Independence Assertions (Test Case 10):**

.. code-block:: cpp

   // After creating both timers:
   EXPECT_EQ(m_pPlatform->testGetTimerMapSize(), initialMapSize + 2);  // Expected: initial + 2
   EXPECT_TRUE(m_pPlatform->testTimerExistsInMap(timerPtr1));       // Expected: timer1 exists
   EXPECT_TRUE(m_pPlatform->testTimerExistsInMap(timerPtr2));       // Expected: timer2 exists
   
   // After destroying timer1:
   EXPECT_EQ(m_pPlatform->testGetTimerMapSize(), initialMapSize + 1);  // Expected: initial + 1
   EXPECT_FALSE(m_pPlatform->testTimerExistsInMap(timerPtr1));      // Expected: timer1 removed
   EXPECT_TRUE(m_pPlatform->testTimerExistsInMap(timerPtr2));       // Expected: timer2 still exists
   EXPECT_TRUE(timer2->isActive());                                 // Expected: timer2 active
   
   // After destroying timer2:
   EXPECT_EQ(m_pPlatform->testGetTimerMapSize(), initialMapSize);   // Expected: returns to initial
   EXPECT_FALSE(m_pPlatform->testTimerExistsInMap(timerPtr2));      // Expected: timer2 removed

**Map State Transition Tracking:**

- **Single Timer:** ``initial`` → ``+1 (create)`` → ``initial (destroy)``
- **Two Timers:** ``initial`` → ``+1`` → ``+2`` → ``+1 (destroy first)`` → ``initial (destroy second)``
- **Validation:** Each operation verified with ``testGetTimerMapSize()`` and ``testTimerExistsInMap()``

Expected Results
----------------

All test cases are expected to:
   - **Timer Creation:** Return valid non-NULL pointers for successful creations
   - **Multi-Session Support:** Create and maintain independent timers for concurrent sessions
   - **Callback Execution:** Invoke callbacks with correct session pointers via Qt event loop
   - **Resource Cleanup:** Properly stop timers, remove from map, free memory on destruction
   - **Error Handling:** Handle NULL/invalid pointers gracefully without crashes
   - **Qt Integration:** Work correctly with QCoreApplication event loop infrastructure
   - **Map Size Transitions:** Timer map size increases by 1 on creation, decreases by 1 on destruction
   - **Map Containment:** Timer exists in map after creation (true), removed after destruction (false)
   - **State Consistency:** Internal map state remains consistent across all operations (initial → initial+N → initial)

Test Execution Notes
--------------------

- Tests use Google Test (GTest) and Google Mock (GMock) frameworks
- Tests use Qt Test utilities (QTest::qWait for event loop processing)
- Tests follow shared test suite pattern with static SetUpTestSuite/TearDownTestSuite
- Requires Qt5::Core and Qt5::Test libraries linked
- Compile with ``-DL1_TEST_BUILD`` flag to enable test access wrappers
- Tests validate IPDTH-58666/58669 multi-session heartbeat timer feature

Build Configuration
-------------------

.. code-block:: cmake

   add_executable(ConvivaPlatformIntegrationTest
       ConvivaPlatformIntegrationTest.cpp
       ConvivaPlatformIntegrationMoc.cpp          # Qt MOC for Q_OBJECT slots
       ConvivaNetworkReplyHandlerMoc.cpp          # Qt MOC for network handler
       ${CMAKE_SOURCE_DIR}/cmaf/logging_service/src/ConvivaPlatformIntegration.cpp
       ${CMAKE_SOURCE_DIR}/cmaf/logging_service/src/ConvivaLoggingProxy.cpp
       ConvivaCCLMock.cpp                         # Conviva CCL SDK mock
       ciscosafecCommonMock.cpp                   # SafeC library mock
   )

   target_compile_definitions(ConvivaPlatformIntegrationTest PRIVATE
       -DL1_TEST_BUILD
       -DENABLE_CONVIVA
       -DDISABLE_CMAF_LOGS
   )

   target_link_libraries(ConvivaPlatformIntegrationTest
       GTest::GTest
       GTest::Main
       GTest::GMock
       Qt5::Core
       Qt5::Test
   )

Related Design Documentation
-----------------------------

- **Design Document:** ``evo_mw_design_rst/IPDTH-58666.rst``
- **JIRA Tickets:** IPDTH-58666, IPDTH-58669
- **Feature:** Multi-session heartbeat timer for concurrent video and ad sessions
- **PR:** #1572 - Enhanced Conviva logging with independent timer support

Key Test Insights
-----------------

1. **Multi-Session Timer Support:** Tests validate that ``m_heartBeatSessionTimersMap`` correctly manages independent timers for video and ad sessions concurrently, ensuring ad session timer destruction doesn't affect video session heartbeat.

2. **Qt Event Loop Dependency:** ``QCoreApplication`` initialization is critical for ``QTimer`` functionality. Without it, ``QTest::qWait()`` and timer signal/slot connections would fail.

3. **L1_TEST_BUILD Macro Approach:** Cleaner than friend class declarations; provides controlled public access to private methods (``testCreateTimer``, ``testDestroyTimer``) and internal state verification helpers (``testGetTimerMapSize``, ``testTimerExistsInMap``) only when ``-DL1_TEST_BUILD`` is defined during test compilation.

4. **Callback Verification:** Tests use global ``g_callbackCount`` and ``g_lastSessionCalled`` to verify timer callbacks execute with correct session pointers, essential for multi-session heartbeat correctness.

5. **Resource Cleanup with Map Verification:** Tests verify timers are properly stopped, removed from internal map (via ``testTimerExistsInMap``), and memory is freed on ``destroyTimer``. Map size transitions are tracked (``testGetTimerMapSize``) to ensure complete cleanup: creation increases size by 1, destruction decreases by 1, preventing memory leaks during session cleanup.

6. **State Consistency Validation:** Each test tracks map state transitions with precise expected values (initial → initial+N → initial), ensuring the internal ``m_heartBeatSessionTimersMap`` remains consistent across all operations and no orphaned timer entries persist after destruction.

**Total Test Cases:** 14

