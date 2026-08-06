CSCampaign Unit Test Cases Documentation
=========================================

This document provides detailed documentation for the unit test cases
implemented in ``cscampaignTest.cpp``.  It includes descriptions of the
test scenarios, use cases, and the expected results for each test case.

Component Under Test
--------------------

*   **Component:** Channel Segmentation Campaign (CSCampaign)
*   **Source File:** ``cscampaign.c``
*   **Test File:** ``cscampaignTest.cpp``

Test Suite Overview
-------------------

The test suite for ``cscampaign`` targets three public functions:

*   ``CSCAMPAIGN_GenerateSegmentedServiceList`` – parses a campaign binary
    file and populates global campaign data structures.
*   ``CSCAMPAIGN_IsEnhancedSegmentedservice`` – looks up a service ID in
    the populated enhanced-segmented-services list.
*   ``CSCAMPAIGN_GetCampaignFileInfo`` – returns the campaign file version
    and file name.

The tests focus on the code modified by EVOLUTION-484:

*   **NULL pointer reset after FreeServiceCampaignData** (line 252 in
    ``cscampaign.c``): ``f_campaign_data.service_campaign_data`` is set to
    ``NULL`` immediately after ``FreeServiceCampaignData`` to prevent a
    double-free when ``CSCAMPAIGN_GenerateSegmentedServiceList`` is called
    again.
*   **MAX_ENHANCED_SEGMENTED_SERVICES guard** – ``DeserializeEnhancedSegSrvs``
    early-returns ``NOT_OK`` when the count exceeds the compile-time maximum,
    preventing a buffer overflow.

Test areas covered:

*   **File read errors:** ``CSUTIL_GetCampaignFileData`` returns ``NOT_OK``.
*   **Invalid header / schema:** Campaign binary has an unexpected record
    type or schema byte.
*   **Version unchanged:** Function exits early when the parsed version
    matches the cached version, avoiding a redundant re-parse.
*   **NULL pointer fix (EVOLUTION-484):** Two campaigns; the second triggers
    ``FreeServiceCampaignData`` for the first, verifying the NULL-reset
    prevents double-free on a subsequent call.
*   **Lookup: service found / not found** (``CSCAMPAIGN_IsEnhancedSegmentedservice``).
*   **File info – data available / file unavailable**
    (``CSCAMPAIGN_GetCampaignFileInfo``).

Test Case Details
-----------------

The following table provides a detailed breakdown of the test cases, their
objectives, scenarios covered, and expected outcomes.

.. list-table::
   :widths: 5 50 55 40
   :header-rows: 1

   * - Sr.No.
     - Test Case/Test Suite Name
     - Scenarios covered
     - Expected Result
   * - 1
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_GetFileDataFailTestNegative``
     - ``CSUTIL_GetCampaignFileData`` returns ``NOT_OK`` (file not found).
     - Function exits without crashing; no further API calls made.
   * - 2
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_InvalidHeaderTestNegative``
     - Campaign binary has record type ``0x00`` (not ``0xFB``), causing the
       ``APPLICABLE_CAMPAIGN`` guard to fail.
     - Function exits with ``NOT_OK``; no campaign data stored.
   * - 3
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_SameVersionTestNegative``
     - Valid header, but parsed version matches the already-cached version
       (``f_campaign_data.num_campaigns > 0`` and versions equal).
     - Function exits early with ``NOT_OK``; campaign data unchanged.
   * - 4
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_ZeroCampaignsTestNegative``
     - Valid header and schema; ``num_campaigns`` field in binary is 0.
     - Function exits without allocating memory or storing campaign data.
   * - 5
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_NullPtrResetAfterFreeTestPositive``
     - Two campaigns. First call: campaign 0 partially succeeds, campaign 1
       ``APPBASE_Malloc`` fails, ``FreeServiceCampaignData`` is invoked for
       campaign 0. Second call: identical binary; verifies
       ``f_campaign_data.service_campaign_data`` was reset to ``NULL`` (PR
       fix) so no double-free occurs.
     - Both calls complete without crashes; verifies the EVOLUTION-484 NULL
       pointer reset.
   * - 6
     - ``CSCAMPAIGN_IsEnhancedSegmentedservice_ServiceFoundTestPositive``
     - ``f_enhanced_seg_srvs_list`` is pre-populated with one service ID.
       ``CSCAMPAIGN_IsEnhancedSegmentedservice`` is called with that ID.
     - Returns ``TRUE``.
   * - 7
     - ``CSCAMPAIGN_GetCampaignFileInfo_DataAvailableTestPositive``
     - ``f_campaign_data.num_campaigns > 0`` (data cached from a prior parse);
       ``CSCAMPAIGN_GetCampaignFileInfo`` called with valid output pointers.
     - Returns ``OK``; ``*version`` reflects cached header version; file name
       is the standard campaign binary path.
   * - 8
     - ``CSCAMPAIGN_GetCampaignFileInfo_FileUnavailableTestNegative``
     - ``f_campaign_data.num_campaigns == 0`` and
       ``CSUTIL_GetCampaignFileData`` returns ``NOT_OK``; called with valid
       output pointers.
     - Returns ``OK``; ``*version`` is ``0xFFFF``; file name is ``"NA"``.
   * - 9
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_EnhancedSegSrvOverflowTestNegative``
     - Binary contains 2 campaigns. Campaign 0 has 64 enhanced service IDs
       (fills ``f_enhanced_seg_srvs_list`` to ``MAX_ENHANCED_SEGMENTED_SERVICES``).
       Campaign 1 has 1 service, which triggers the overflow guard when
       ``DeserializeEnhancedSegSrvs`` checks
       ``num_enhanced_seg_srvs >= MAX_ENHANCED_SEGMENTED_SERVICES``.
     - ``ParseCampaignData`` returns ``NOT_OK`` for campaign 1; the outer loop
       clears campaign and list counters; no out-of-bounds write occurs.
       Validates the array-overflow guard introduced in commit c7d1288e.
   * - 10
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_ZeroEnhancedSrvsQuickSortGuardTestPositive``
     - Binary contains 1 campaign with 0 enhanced services.
       ``ParseCampaignData`` succeeds; ``f_enhanced_seg_srvs_list.num_enhanced_seg_srvs``
       remains 0 after parsing.  The ``if (num_enhanced_seg_srvs > 0)`` guard
       prevents the ``QuickSort`` call from computing ``0 - 1`` (USHORT underflow
       → 0xFFFF passed as ``SHORT high``).
     - Function completes without crash or sanitizer error; no out-of-bounds
       access occurs.  Validates the Coverity CWE-190 fix.
   * - 11
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_ParseCampaignDataFailsFirstCampaignTestNegative``
     - Binary contains 1 campaign; ``APPBASE_Malloc`` for ``enhanced_seg_srvs``
       fails on the very first campaign (``campaigns_cnt == 0``), so the
       ``if (campaigns_cnt > 0)`` underflow guard keeps the counter at 0.
       ``FreeServiceCampaignData`` is called with 0 campaigns (frees the
       array pointer only).
     - Function completes without crash; ``f_campaign_data.num_campaigns``
       reset to 0; no USHORT underflow.  Validates the Coverity CWE-190 fix
       for the ``campaigns_cnt`` decrement guard.
   * - 12
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_UnknownServiceCampaignFieldTypeTestNegative``
     - Binary contains 1 campaign with 1 enhanced service and 1 service
       campaign.  The service campaign's single field has an unknown type
       byte (``0xFF``), which triggers the ``default: status = NOT_OK``
       case added in Fix 2.
     - ``DeserializeServiceCampaignData`` returns ``NOT_OK``; the outer
       loop clears the campaign data.  Confirms Fix 2 prevents silent
       offset mis-alignment on unknown field types.
   * - 13
     - ``CSCAMPAIGN_GetCampaignFileInfo_FfsPresentFreesBufferTestPositive``
     - No campaign data is cached (``num_campaigns == 0``);
       ``CSUTIL_GetCampaignFileData`` succeeds, returning a 32-byte buffer.
       Fix 3 added ``APPBASE_Free((void**)&binary_data)`` after the
       ``strcpy_s`` call in this branch.
     - ``APPBASE_Free`` is called exactly once for ``binary_data``; no
       memory leak.  Returns ``OK`` with ``version == 0xFFFF``.
   * - 14
     - ``CSCAMPAIGN_GetSwitchedServiceCampaign_NullProfileIdListTestNegative``
     - ``CSCAMPAIGN_GetSwitchedServiceCampaign`` called with ``NULL``
       ``profile_id_list``.  The first operand ``(NULL != profile_id_list)``
       is ``FALSE``; logical-AND short-circuits remaining checks including
       ``IsCampaignActive``.
     - Returns ``FALSE`` immediately; ``ENGAPIAppBaseGetCurrentUTCTimeAsLong``
       is not called (verified via ``Times(0)`` expectation).
   * - 15
     - ``CSCAMPAIGN_GetSwitchedServiceCampaign_NullSwitchedCampaignTestNegative``
     - ``CSCAMPAIGN_GetSwitchedServiceCampaign`` called with ``NULL``
       ``switched_campaign``.  After the first operand evaluates to ``TRUE``,
       ``(NULL != switched_campaign)`` is ``FALSE`` and short-circuits.
     - Returns ``FALSE`` immediately; ``ENGAPIAppBaseGetCurrentUTCTimeAsLong``
       is not called.
   * - 16
     - ``CSCAMPAIGN_GetSwitchedServiceCampaign_NullServiceCampaignDataTestNegative``
     - ``CSCAMPAIGN_GetSwitchedServiceCampaign`` called with valid
       ``profile_id_list`` and ``switched_campaign`` when
       ``f_campaign_data.service_campaign_data`` is ``NULL`` (no campaign
       parsed).  The new guard added in commit 1914cc030,
       ``(NULL != f_campaign_data.service_campaign_data)``, short-circuits
       before ``IsCampaignActive()`` is invoked.
     - Returns ``FALSE`` immediately without calling
       ``ENGAPIAppBaseGetCurrentUTCTimeAsLong``.  Validates the new NULL
       guard prevents dereferencing an uninitialised pointer.
   * - 17
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_SingleEnhancedSegSrvNoSortTestPositive``
     - Binary contains 1 campaign with exactly 1 enhanced service and 0
       service campaigns.  After a successful parse,
       ``f_enhanced_seg_srvs_list.num_enhanced_seg_srvs == 1``.  The
       tightened sort guard ``(num_enhanced_seg_srvs > 1)`` evaluates to
       ``FALSE`` so ``QuickSort`` is NOT called.  A subsequent call to
       ``CSCAMPAIGN_IsEnhancedSegmentedservice`` with the same service ID
       confirms the list is correctly populated despite skipping the sort.
     - Function completes without crash; ``CSCAMPAIGN_IsEnhancedSegmentedservice(0x0101)``
       returns ``TRUE``; ``CSCAMPAIGN_IsEnhancedSegmentedservice(0x0202)``
       returns ``FALSE``.  Validates the commit 1914cc030 fix (``> 0`` →
       ``> 1``) for the single-element QuickSort guard.
