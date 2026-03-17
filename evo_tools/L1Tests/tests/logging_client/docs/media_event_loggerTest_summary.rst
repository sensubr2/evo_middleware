.. _media_event_loggertest_summary:

===============================================
Media Event Logger L1 Test Cases Summary
===============================================

Component Under Test
--------------------

**Source File:** ``cmaf/logging_client/media_event_logger.c``

**Functions:** 
- ``NotifyAdBreakStartEvent()``
- ``NotifyAdBreakEndEvent()``

**Purpose:** These functions provide ad break event notifications for Conviva analytics integration during VOD playback. They extract ad metadata from URL parameters, determine ad position (pre-roll, mid-roll, post-roll), and send formatted notifications to the logging service.

Test Suite Overview
-------------------

This comprehensive test suite validates ad break event notification functions for Conviva analytics integration. The tests focus on:

* **Ad Position Detection:** URL-based adType parameter extraction with case-insensitive mapping
* **Fallback Logic:** Position calculation based on start_position when URL extraction fails
* **Metadata Extraction:** Ad duration, title, ID extraction from URL parameters
* **Input Validation:** NULL pointer handling, empty parameter scenarios
* **Message Formatting:** Proper construction of notification messages with all required fields
* **Session Integration:** Integration with streaming session context and content metadata

Test Cases Summary
------------------

The following table provides a detailed summary of all test cases implemented for ad break event notifications:

.. list-table::
   :widths: 5 35 50 10
   :header-rows: 1

   * - No.
     - Test Case Name
     - Test Scenario
     - Type
   * - 1
     - ``NotifyAdBreakStartEvent_ValidMidRollAd_TestPositive``
     - Verify mid-roll ad notification with URL parameter extraction. Tests complete flow including adType=mid-roll extraction from URL, proper case mapping to "Mid-roll", and all metadata fields (adDuration=10, adId=GDFP_138417926925, assetName=ad_video). Validates complete SafeC function call chain for URL parsing.
     - Positive
   * - 2
     - ``NotifyAdBreakStartEvent_ValidPreRollAd_TestPositive``
     - Verify pre-roll ad notification with position determined by timing. Tests condition: contentStartPosition > 0 && adBreakEndPosition <= contentStartPosition evaluates to TRUE (15000 > 0 && 15000 <= 15000), resulting in adPosition=Pre-roll with proper case formatting.
     - Positive
   * - 3
     - ``NotifyAdBreakStartEvent_AdTypeExtractedFromURL_TestPositive``
     - Verify adType URL parameter extraction overrides position calculation. Tests that adType=pre-roll from URL is mapped to proper case "Pre-roll" even when startPosition would normally indicate post-roll timing.
     - Positive
   * - 4
     - ``NotifyAdBreakStartEvent_NullAdId_TestPositive``
     - Verify ad notification when adEventInfo.id is NULL but adId exists in URL. Tests successful extraction of adId=GDFP_138417926925 from URL parameters when event info field is NULL.
     - Positive
   * - 5
     - ``NotifyAdBreakStartEvent_EmptyStreamUrl_TestPositive``
     - Verify handling when sessionInfo[CURRENT].url is empty string. Tests that empty streamUrl is safely included in notification message without causing errors.
     - Positive
   * - 6
     - ``NotifyAdBreakStartEvent_NullAdEventInfo_TestNegative``
     - Verify NULL adEventInfo parameter handling. Tests early return validation—function should exit without calling NotifyLoggingEvent when adEventInfo is NULL.
     - Negative
   * - 7
     - ``NotifyAdBreakStartEvent_NullContentInfo_TestNegative``
     - Verify NULL contentInfo parameter handling. Tests early return validation—function should exit without calling NotifyLoggingEvent when contentInfo is NULL.
     - Negative
   * - 8
     - ``NotifyAdBreakStartEvent_NullAdMessage_TestPositive``
     - Verify fallback to adEventInfo.id when admessage is NULL. Tests that adId=test_ad_12345 is extracted from event info field and adPosition=Mid-roll is calculated from timing (contentEndPosition=0 triggers mid-roll fallback).
     - Positive
   * - 9
     - ``NotifyAdBreakEndEvent_SessionEndedTrue_TestPositive``
     - Verify ad break end notification with session ended flag TRUE. Tests message contains "#adBreakSessionEnded=true" and contentType from session info.
     - Positive
   * - 10
     - ``NotifyAdBreakEndEvent_SessionEndedFalse_TestPositive``
     - Verify ad break end notification with session ended flag FALSE. Tests message contains "#adBreakSessionEnded=false" indicating more ads to follow in the break.
     - Positive
   * - 11
     - ``NotifyAdBreakEndEvent_NonZeroValue_TestPositive``
     - Verify C boolean semantics—non-zero value (2) treated as TRUE. Tests that any non-zero value results in "#adBreakSessionEnded=true" per C semantics.
     - Positive
   * - 12
     - ``NotifyAdBreakEndEvent_ZeroValue_TestPositive``
     - Verify C boolean semantics—zero value treated as FALSE. Tests that zero value results in "#adBreakSessionEnded=false" message.
     - Positive

Test Coverage Analysis
----------------------

**NotifyAdBreakStartEvent Coverage:**
   - URL parameter extraction (adType, adId, adTitle, adDuration): ✓
   - Case-insensitive adType mapping (pre-roll/PRE-ROLL → Pre-roll): ✓
   - Fallback position calculation based on timing: ✓
   - NULL pointer validation (adEventInfo, contentInfo, admessage): ✓
   - Empty string handling (streamUrl, adId): ✓
   - SafeC function integration (strnlen_s, strstr_s, strncpy_s, strncasecmp_s): ✓

**NotifyAdBreakEndEvent Coverage:**
   - Boolean TRUE/FALSE handling: ✓
   - Non-zero value semantics: ✓
   - Zero value semantics: ✓
   - Message formatting with session ended flag: ✓

**Scenario Coverage:**
   - Pre-roll ad scenarios: 3 test cases
   - Mid-roll ad scenarios: 2 test cases
   - URL extraction scenarios: 4 test cases
   - NULL validation scenarios: 3 test cases
   - Ad break end scenarios: 4 test cases
   - Total test cases: **12**

Implementation Details
----------------------

**NotifyAdBreakStartEvent Function:**
   - Validates input parameters (NULL checks for adEventInfo and contentInfo)
   - Extracts ad metadata from URL message using SafeC string functions
   - Maps adType to proper case: "Pre-roll", "Mid-roll", "Post-roll"
   - Fallback position calculation when URL extraction fails
   - Constructs formatted message: ``#contentType=<type>#assetName=<name>#streamUrl=<url>#adId=<id>#adPosition=<position>#adDuration=<duration>``
   - Calls ``NotifyLoggingEvent("MEDIA_PLAYBACK", "ADBREAK_START", INFO, message)``

**NotifyAdBreakEndEvent Function:**
   - Accepts boolean flag for session ended status
   - Constructs message: ``#adBreakSessionEnded=<true|false>#contentType=<type>``
   - Calls ``NotifyLoggingEvent("MEDIA_PLAYBACK", "ADBREAK_END", INFO, message)``
   - No input validation performed

Expected Results
----------------

All test cases are expected to:
   - Execute SafeC function chains correctly for URL parsing
   - Handle NULL pointers gracefully with early returns
   - Map ad position types to proper case formatting
   - Construct properly formatted notification messages
   - Integrate with streaming session context

Test Execution Notes
--------------------

- Tests use Google Test (GTest) and Google Mock (GMock) frameworks
- Tests use ``EvoBaseFixture`` pattern with ``Media_event_loggerMocks``
- SafeC library functions mocked: ``strnlen_s``, ``memset_s``, ``strstr_s``, ``strncpy_s``, ``strncasecmp_s``
- Helper function ``SetupSessionInfo()`` initializes session context
- Mock expectations validate exact call counts based on code flow analysis
- Tests cover complete IPDTH-58666 ad break notification feature

Related Design Documentation
-----------------------------

- **Design Document:** ``evo_mw_design_rst/IPDTH-58666.rst``
- **JIRA Tickets:** IPDTH-58666, IPDTH-58668, IPDTH-58669
- **Feature:** Conviva notification for ad break events with struct-based APIs

**Total Test Cases:** 12

