.. _convivaLoggingProxyTest_summary:

===========================================================
ConvivaLoggingProxy handleCrashEvent L1 Test Cases Summary
===========================================================

Component Under Test
--------------------

**Source File:** ``cmaf/logging_service/src/ConvivaLoggingProxy.cpp``

**Functions:**

- ``handleCrashEvent()``
- ``onCrashEventTimerExpired()`` (exercised indirectly via timer lifecycle tests)

**Purpose:** These functions implement Conviva App Tracker crash reporting.
``handleCrashEvent()`` starts the tracker, optionally sets application info,
sends an error event containing a JSON crash message, and starts a 10-second
QTimer.  When the timer fires, ``onCrashEventTimerExpired()`` stops the
tracker.  The tests validate all code paths in ``handleCrashEvent()``,
including card-id presence, app-version handling, memset_s failure tolerance,
timer creation/reuse semantics, and snprintf boundary conditions.

Test Suite Overview
-------------------

This comprehensive test suite validates ``ConvivaLoggingProxy::handleCrashEvent()``
focusing on:

* **Card-ID paths:** Non-empty card-id (user_id forwarded to tracker),
  empty card-id (null user_id).
* **App-version paths:** Valid version (``cat_set_application_info`` called),
  null/empty version (``cat_set_application_info`` skipped).
* **Error handling:** ``cat_set_application_info`` returns ``CAT_ERROR``
  (code continues), ``memset_s`` returns ``EINVAL`` (code continues).
* **Timer lifecycle:** First call creates and starts timer; second call with
  active timer stops and restarts; second call with inactive timer just
  restarts.
* **Boundary conditions:** App-version exactly at ``CAT_MAX_APP_VERSION_LENGTH-1``
  (no truncation), app-version exceeding the maximum (snprintf truncation, no
  buffer overflow).

Test Cases Summary
------------------

The following table provides a detailed summary of all 10 test cases:

.. list-table::
   :widths: 5 45 40 10
   :header-rows: 1

   * - No.
     - Test Case Name
     - Test Scenario
     - Type
   * - 1
     - ``handleCrashEvent_WithCardIdAndValidAppVersionTestPositive``
     - Set m_cardId="test-card-123" and appVersion="2.5.1". Verify that
       cat_start_tracker is called once with a non-null user_id,
       cat_set_application_info is called once (returns CAT_SUCCESS),
       cat_track_application_error is called once, and the crash-event
       QTimer is non-null and active after the call.
     - Positive
   * - 2
     - ``handleCrashEvent_WithEmptyCardIdTestPositive``
     - Set m_cardId="" (empty) and appVersion="2.5.1". Verify that
       cat_start_tracker is still called once (with NULL user_id),
       cat_track_application_error is called once, and the timer is active.
       Confirms the empty-card-id branch does not skip tracker startup.
     - Positive
   * - 3
     - ``handleCrashEvent_WithNullAppVersionTestPositive``
     - Set m_cardId="card1" and appVersion=QString() (null). Verify that
       cat_set_application_info is NOT called (Times 0) because the null
       check guards the call, while cat_start_tracker and
       cat_track_application_error are each called once. Timer is active.
     - Positive
   * - 4
     - ``handleCrashEvent_WithEmptyAppVersionTestPositive``
     - Set m_cardId="card1" and appVersion="" (empty string). Verify that
       cat_set_application_info is NOT called (Times 0) because isEmpty()
       returns true, while cat_track_application_error is called once.
       Timer is active after the call.
     - Positive
   * - 5
     - ``handleCrashEvent_SetApplicationInfoFailureTestNegative``
     - Set valid m_cardId="card-fail" and appVersion="2.5.1", but configure
       cat_set_application_info to return CAT_ERROR. Verify that code
       continues after the failure: cat_track_application_error is still
       called once and the timer is started. Confirms graceful degradation
       when application info upload fails.
     - Negative
   * - 6
     - ``handleCrashEvent_MemsetFailureTestNegative``
     - Configure memset_s to return EINVAL. Verify that the function logs
       the failure and continues: cat_track_application_error is called once
       and the timer is active. Confirms the code is resilient to SafeC
       memset_s failures.
     - Negative
   * - 7
     - ``handleCrashEvent_TimerAlreadyActiveTestPositive``
     - Call handleCrashEvent() twice in succession with appVersion="2.5.1".
       After the first call the timer is active. The second call enters the
       else-if(isActive()) branch, stops the running timer, then restarts it.
       Verify cat_track_application_error is called exactly 2 times total and
       the timer is still active after the second call.
     - Positive
   * - 8
     - ``handleCrashEvent_TimerExistsButNotActiveTestPositive``
     - Call handleCrashEvent() once, then manually stop the timer, then call
       again. The second call finds m_crashEventTimer != nullptr but
       !isActive(), skipping the stop branch and directly calling
       start(10000). Verify cat_track_application_error is called 2 times
       total and the timer is active after the second call.
     - Positive
   * - 9
     - ``handleCrashEvent_AppVersionExactMaxLengthTestPositive``
     - Set appVersion to a string of exactly CAT_MAX_APP_VERSION_LENGTH-1=63
       characters. Verify that the full string fits in app_info.app_version
       without truncation: cat_set_application_info is called once and the
       timer is active. Validates the maximum-fits boundary condition for
       the snprintf call.
     - Positive
   * - 10
     - ``handleCrashEvent_AppVersionExceedsMaxLengthTestPositive``
     - Set appVersion to a string of CAT_MAX_APP_VERSION_LENGTH+10=74
       characters. Verify that snprintf safely truncates the string to 63
       chars+null without a buffer overflow: cat_set_application_info is
       called once, EXPECT_NO_THROW passes, and the timer is active.
       Validates the overflow-truncation boundary condition.
     - Positive

Test Coverage Analysis
----------------------

**handleCrashEvent Function Coverage:**

   - Non-empty card-id (user_id forwarded): ✓
   - Empty card-id (null user_id): ✓
   - Non-null / non-empty app-version (cat_set_application_info called): ✓
   - Null app-version (cat_set_application_info skipped): ✓
   - Empty app-version (cat_set_application_info skipped): ✓
   - cat_set_application_info failure (continues): ✓
   - memset_s failure (continues): ✓
   - Timer created on first call: ✓
   - Timer stopped and restarted when already active: ✓
   - Timer restarted when exists but not active: ✓
   - App-version exactly at max field length: ✓
   - App-version exceeding max field length (truncation): ✓

**Scenario Coverage:**

   - Positive test cases: 8
   - Negative test cases: 2
   - Total test cases: **10**

Implementation Details
----------------------

**Test Class Structure:**

.. code-block:: cpp

   class ConvivaLoggingProxyMocks
       : public ConvivaCCLMock
       , public ciscosafecCommonMock
   {
   public:
       virtual ~ConvivaLoggingProxyMocks() {}
   };

   class ConvivaLoggingProxyTest : public ::testing::Test
   {
   public:
       static void SetUpTestSuite()
       {
           if (!QCoreApplication::instance()) {
               static int argc = 1;
               static char* argv[] =
                   {(char*)"ConvivaLoggingProxyTest", nullptr};
               s_pQApp = new QCoreApplication(argc, argv);
           }
           s_pLoggingService = new LoggingService();
           s_pLoggingProxy =
               ConvivaLoggingProxy::GetInstance(s_pLoggingService);
       }

       void SetUp() override
       {
           m_pMocks = new ConvivaLoggingProxyMocks();
           _evo_moduleMocks.reset(m_pMocks);

           ON_CALL(*m_pMocks, cat_start_tracker(_, _))
               .WillByDefault(Return(CAT_SUCCESS));
           ON_CALL(*m_pMocks, memset_s(_, _, _, _))
               .WillByDefault([](void *d, size_t, int c, size_t n) {
                   memset(d, c, n); return EOK; });
           /* ... other ON_CALL defaults ... */

           m_pLoggingProxy->testSetCardId("");
           m_pPlatform->testSetAppVersion("");
       }
   };

**L1 Test Access Pattern:**

.. code-block:: cpp

   /* ConvivaLoggingProxy.h - L1 test-only accessors */
   #ifdef L1_TEST_BUILD
       void testSetCardId(const QString& cardId) { m_cardId = cardId; }
       QTimer* testGetCrashEventTimer() { return m_crashEventTimer; }
   #endif

   /* ConvivaPlatformIntegration.h (test override) - L1 test accessor */
   void testSetAppVersion(const QString& version)
   {
       m_ivpAppVersion = version;
   }

**Combined Mock Strategy:**

``ConvivaLoggingProxyMocks`` inherits from both ``ConvivaCCLMock`` and
``ciscosafecCommonMock``.  Storing an instance of this class in
``_evo_moduleMocks`` allows ``GetInstance<ConvivaCCLMock>()`` and
``GetInstance<ciscosafecCommonMock>()`` to both succeed via ``dynamic_cast``
at runtime.

Expected Results
----------------

All test cases are expected to:

   - **cat_start_tracker:** Called exactly once per ``handleCrashEvent()``
     invocation.
   - **cat_set_application_info:** Called once when app-version is
     non-null and non-empty; never called otherwise.
   - **cat_track_application_error:** Called exactly once per invocation,
     even when upstream steps fail.
   - **Timer state:** Active after each call to ``handleCrashEvent()``.
   - **Error tolerance:** Function completes without exceptions when
     ``cat_set_application_info`` or ``memset_s`` returns an error code.
   - **Buffer safety:** snprintf correctly truncates an oversized app-version
     string without overflow.

Test Execution Notes
--------------------

- Tests use Google Test (GTest) and Google Mock (GMock) frameworks.
- ``QCoreApplication`` is initialised once in ``SetUpTestSuite()`` so that
  ``QTimer::start()`` and Qt signal/slot connections work correctly.
- The ``ConvivaLoggingProxy`` singleton is created once and shared across
  all tests; per-test state (card-id, app-version, timer) is reset in
  ``SetUp()`` for full isolation.
- Compile with ``-DL1_TEST_BUILD`` to enable test-only accessors.
- The ``-DSAFEC_LIB_SUPPORT`` flag ensures ``memset_s`` resolves to the
  SafeC mock rather than the inline stub.

Build Configuration
-------------------

.. code-block:: cmake

   set(TEST_FILES
       services/logging_service/ConvivaLoggingProxyTest.cpp)

   set(SOURCE_FILES
       ${SRC_FILE_OFFSET}/code/evo_middleware/cmaf/logging_service/src/
           ConvivaLoggingProxy.cpp)

   set(MOCK_FILES
       ${MOCK_FILE_OFFSET}/cmaf_ib/services/logging_service/
           ConvivaLoggingProxyMoc.cpp
       ${MOCK_FILE_OFFSET}/cmaf_ib/services/logging_service/
           ConvivaCCLMock.cpp
       ${MOCK_FILE_OFFSET}/ciscosafec/ciscosafecCommonMock.cpp)

   add_definitions(-DL1_TEST_BUILD -DENABLE_CONVIVA -DSAFEC_LIB_SUPPORT)

**Total Test Cases:** 10
