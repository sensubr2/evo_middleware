CSCampaign Unit Test Cases Documentation
========================================

This document provides detailed documentation for the unit test cases implemented in ``cscampaignTest.cpp``. It includes descriptions of the test scenarios, use cases, and the expected results for each test case.

Component Under Test
--------------------

*   **Component:** Channel Segmentation Campaign Parser (CSCampaign)
*   **Source File:** ``cscampaign.c``
*   **Test File:** ``cscampaignTest.cpp``

Campaign state uses ``CAMPAIGN_CONTEXT.header``, ``campaign``, ``promotext``
and ``seg_srvs_list``. ``CAMPAIGN.user_data`` holds parsing size and persistence
flags; ``cpgns_scripts`` owns ``CAMPAIGN_SCRIPTS`` entries with substitution
services in ``subs_index_srvs`` and service campaigns in ``serv_cpgns``.
``SEGMENTED_SERVICES.service_ids`` retains the 64-entry aggregate lookup limit.
The header-commit regression verifies that rejected replacements retain the
previous header, while successful replacements publish header and scripts together.

Repeated service-campaign field tags keep the first value. Later occurrences
are bounds-checked and consumed without overwriting fields or allocating another
Profile-ID list. Truncated duplicate payloads still reject the candidate and
retain the previously accepted Campaign.

If FFS writing fails, Campaign processing closes the handle and attempts to delete the
partial FFS Campaign. Cleanup preserves the original write error, tolerates an
already missing file and logs other deletion failures. Persistence remains
pending and accepted RAM data remains available; this is not power-loss recovery.

Stored Campaign loading deletes an FFS file only after required binary parsing
identifies invalid data (header/schema, bounds, counts/tags, capacity or trailing
bytes). Private failure reasons distinguish malformed data from allocation and
internal failures. Read failures leave the file untouched. Candidate/input
cleanup precedes deletion, and deletion errors do not replace the parsing error.
Acquired RAM rejection never deletes FFS. Existing optional schema-2 promo
tolerance and persistence-pending semantics are unchanged.

Required-byte checks use the private EOF BREAK/RETURN macros, which delegate
bounds validation, logging and failure classification to
``HasRequiredCampaignBytes``. Macro arguments are evaluated once, and BREAK
continues to exit the nearest caller loop or switch.

The stored and acquired public entry points both take only an update-result
pointer. Campaign processing owns file reads, input-buffer cleanup and acquired
FFS persistence. Acquisition calls the acquired entry point before removing the
RAM file and releasing the MHC module. A persistence failure returns its error
with result UPDATED, retains the accepted cache and leaves persistence pending.
The acquired entry point calls ``ProcessCampaignBinaryData`` directly and
updates RAM-source/persistence flags itself. Parser-only test adapters parse
and seed RAM-source state without file I/O; runtime acquisition tests still
exercise the complete production processing path.

The Campaign test and ``cscampaign_test_support.c`` both enable
``FEATURE_TMPFS_SUPPORT`` through per-source CMake definitions. The support
source compiles the production Campaign implementation, so its RAM-reader
configuration must match the test's fixed-path expectations.

Known-missing FFS files are created without an initial delete, including on
persistence retries. Acquisition still removes the acquired RAM file after
processing; write-failure tests expect this separately from partial-FFS cleanup.

Test Suite Overview
-------------------

The test suite for `cscampaign` targets the public interfaces of the channel segmentation campaign parser. These interfaces are responsible for reading and parsing the campaign binary file, caching the parsed campaign data, exposing enhanced segmented service lookups, and resolving the switched service campaign that applies to a given segmented service for a set of user profiles. The tests aim to ensure the robustness and correctness of these interfaces by covering:

The current checked-in suite comprises 108 expanded test cases: 26 existing
campaign tests and 82 promo-text tests, including parameterized cases.

*   **Campaign File Information Retrieval (`CSCAMPAIGN_GetCampaignFileInfo`):**
    *   NULL output pointer validation for both the version and file-name parameters.
    *   Reporting the file name when the campaign file is present in FFS but no parsed data is cached (version reported as unknown, 0xFFFF).
    *   The "NA" fallback when neither cached data nor an FFS file is available.
*   **Enhanced Segmented Service Lookup (`CSCAMPAIGN_IsEnhancedSegmentedservice`):**
    *   Lookup against an empty cached list returns FALSE.
*   **Switched Service Campaign Resolution (`CSCAMPAIGN_GetSwitchedServiceCampaign`):**
    *   NULL input validation for the profile id list and the switched-campaign output.
    *   Empty-cache handling when no campaign data is cached (early-exit before the UTC time check).
    *   Expired-campaign handling when a matching campaign is cached but its window has elapsed (time check exercised, returns FALSE).
    *   Positive resolution when an active, matching campaign is cached (correct switched service returned).
*   **Segmented Service List Generation (`CSCAMPAIGN_GenerateSegmentedServiceList`):**
    *   Early-exit when the campaign file read fails.
    *   Early-exit when the campaign file read returns a NULL data buffer.
    *   Early-exit when the campaign data size is zero, ensuring the returned buffer is released.
    *   Header and service-campaign parsing, cache commit, enhanced-service capacity,
      malformed service-campaign fields and exact/trailing-data offset checks.
  *   **Optional Promo Text Parsing and Retrieval:**
    *   Promo payload is parsed only for campaign schema 2; schema 1 campaign-only
      binaries remain valid and schema 1 with appended promo bytes is rejected.
    *   Schema 2 with and without the optional promo block, including cache replacement
      by a newer campaign that omits promo data.
    *   Global blocks with no profile IDs, profile-restricted blocks, matching and
      nonmatching profiles, profile refresh/removal, and empty profile lists.
    *   Supported languages, UTF-8 text, English fallback, start-inclusive/end-exclusive
      time boundaries, and `show_balance` / `show_due_date` flags.
    *   Optional-payload framing, block and field parsing, malformed cached content,
      allocation failures, profile-storage failures, and fixed-capacity boundaries.

  The promo tests use one fixed raw campaign binary with the alternate mock payload
  appended directly after valid service-campaign data. The payload is schema 2 and
  contains global English fallback plus Hindi, Tamil, Telugu, Kannada, Malayalam and
  Bengali localized text, followed by a separate Hindi block restricted to profiles
  0xD2 and 0x64. No vectors or runtime language-tag rewrites are used.

Test Case Details
-----------------

FFS persistence recovery regressions cover empty files and other stored-header
read failures: the accepted acquired campaign replaces the unreadable file.
A confirmed missing file is created without a delete attempt. The common
``APPBASE_OFSDelete`` wrapper maps removal errors, including not-found, to
generic ERROR; trying to remove an already absent file would prevent creation.
Successful repair clears persistence pending, so another delivery of the same
version skips persistence. Failed repair deletion and existing open/write/close
failure cases retain persistence pending for retry.

The following table provides a detailed breakdown of the test cases, their objectives, scenarios covered, and expected outcomes.

.. list-table::
   :widths: 5 50 55 40
   :header-rows: 1

   * - Sr.No.
     - Test Case/Test Suite Name
     - Scenarios covered
     - Expected Result
   * - 1
     - ``CSCAMPAIGN_GetCampaignFileInfo_NullVersion_TestNegative``
     - The version output pointer is NULL.
     - Function returns `NOT_OK`; `CSUTIL_GetCampaignFileData` not called.
   * - 2
     - ``CSCAMPAIGN_GetCampaignFileInfo_NullFileName_TestNegative``
     - The file_name output pointer is NULL.
     - Function returns `NOT_OK`; `CSUTIL_GetCampaignFileData` not called.
   * - 3
     - ``CSCAMPAIGN_GetCampaignFileInfo_FilePresentInFFS_TestPositive``
     - No parsed data cached; `CSUTIL_GetCampaignFileData` returns `OK` with a non-NULL FFS buffer.
     - Function returns `OK`; version reported as unknown (0xFFFF); file name populated; returned FFS buffer freed via `APPBASE_Free` (no leak).
   * - 4
     - ``CSCAMPAIGN_GetCampaignFileInfo_FileNotAvailable_TestNegative``
     - No parsed data cached; `CSUTIL_GetCampaignFileData` returns `NOT_OK` (no FFS file).
     - Function returns `OK`; version reported as unknown (0xFFFF); file name set to "NA".
   * - 5
     - ``CSCAMPAIGN_IsEnhancedSegmentedservice_EmptyList_TestNegative``
     - The cached enhanced segmented service list is empty.
     - Function returns `FALSE` for the requested service id.
   * - 6
     - ``CSCAMPAIGN_GetSwitchedServiceCampaign_NullProfileList_TestNegative``
     - The profile id list pointer is NULL.
     - Function returns `FALSE`; `ENGAPIAppBaseGetCurrentUTCTimeAsLong` not called.
   * - 7
     - ``CSCAMPAIGN_GetSwitchedServiceCampaign_NullOutput_TestNegative``
     - The switched_campaign output pointer is NULL.
     - Function returns `FALSE`; `ENGAPIAppBaseGetCurrentUTCTimeAsLong` not called.
   * - 8
     - ``CSCAMPAIGN_GetSwitchedServiceCampaign_NoCachedCampaignData_TestNegative``
     - Valid parameters are supplied, but no campaign data is cached (empty cache, ``service_campaign_data == NULL``).
     - Function returns `FALSE` through the early-exit path; `ENGAPIAppBaseGetCurrentUTCTimeAsLong` not called (`Times(0)`).
   * - 9
     - ``CSCAMPAIGN_GetSwitchedServiceCampaign_CampaignPresentButExpired_TestNegative``
     - A matching campaign is cached but its active window has expired; UTC time is forced past the campaign end.
     - Function returns `FALSE`; the campaign-active UTC time check is exercised (`ENGAPIAppBaseGetCurrentUTCTimeAsLong` called).
   * - 10
     - ``CSCAMPAIGN_GetSwitchedServiceCampaign_ActiveMatchingCampaign_TestPositive``
     - An active, matching campaign is cached for the requested segmented service and profile; UTC time falls within the active window.
     - Function returns `TRUE`; the correct switched service campaign is returned.
   * - 11
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_GetFileDataError_TestNegative``
     - `CSUTIL_GetCampaignFileData` returns `NOT_OK`.
     - Function exits without parsing; `APPBASE_Free` not called.
   * - 12
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_NullFileData_TestNegative``
     - `CSUTIL_GetCampaignFileData` returns `OK` with a NULL data buffer.
     - Function exits without parsing; `APPBASE_Free` not called.
   * - 13
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_ZeroDataSize_TestNegative``
     - `CSUTIL_GetCampaignFileData` returns `OK` with a non-NULL buffer but zero data size.
     - Function exits without parsing; returned buffer released via `APPBASE_Free`.
   * - 14
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_InvalidHeaderRecordType_TestNegative``
     - Campaign binary contains an invalid `record_type` byte (not ``0xFB``). `APPLICABLE_CAMPAIGN` check fails immediately after `ParseCampaignHeader`.
     - `ParseCampaignHeader` returns `NOT_OK`; no memory allocated; binary freed.
   * - 15
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_InvalidHeaderSchema_TestNegative``
    - Campaign binary has a valid `record_type` but an unsupported `schema` byte (0x03; supported schemas are 0x01 and 0x02). `APPLICABLE_CAMPAIGN` check fails.
     - `ParseCampaignHeader` returns `NOT_OK`; no memory allocated; binary freed.
   * - 16
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_ZeroCampaigns_TestPositive``
     - Campaign binary header is valid but `num_campaigns == 0`. No campaign iteration occurs.
     - Module cache populated with `num_campaigns = 0`; `APPBASE_Malloc` not called for campaign data; binary freed.
   * - 17
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_MallocForCampaignDataFails_TestNegative``
     - Campaign header is valid, `num_campaigns > 0`, but `APPBASE_Malloc` fails for the campaign data array.
     - Allocation failure handled; `FreeServiceCampaignData` not called for unallocated data; binary freed.
   * - 18
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_SingleCampaignParsed_TestPositive``
     - Full happy-path parse: valid header, one campaign with one enhanced segmented service ID, one service campaign with zero fields.
     - `num_campaigns == 1` cached; `APPBASE_Malloc` called for campaign data; only the input binary is freed during parse, while the parsed campaign allocations remain cached until fixture teardown.
   * - 19
     - ``CSCAMPAIGN_GetCampaignFileInfo_ParsedDataCached_TestPositive``
     - `CSCAMPAIGN_GenerateSegmentedServiceList` successfully parses a campaign binary (populates the cache), then `CSCAMPAIGN_GetCampaignFileInfo` is called.
     - `CSCAMPAIGN_GetCampaignFileInfo` returns `OK` and reports the correct cached version without re-reading from FFS.
   * - 20
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_FilePresentInFFS_FreesBinaryBuffer_Test``
     - `CSUTIL_GetCampaignFileData` returns a campaign binary; `CSCAMPAIGN_GenerateSegmentedServiceList` parses it and frees the FFS buffer.
     - Enhanced service 100 cached (`CSCAMPAIGN_IsEnhancedSegmentedservice` returns TRUE); `APPBASE_Free` is called on the returned binary; no leak path exists.
   * - 21
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_EnhancedServiceListAtCapacity_TestBoundary``
     - Campaign binary declares an enhanced segmented service list filled to array capacity (64 service IDs, 100..163). Exercises the loop at/near the array bound.
     - All in-capacity IDs are cached (`CSCAMPAIGN_IsEnhancedSegmentedservice` returns TRUE for the first, middle, and last IDs); an out-of-range ID (164) returns FALSE; no off-by-one over/underflow.
   * - 22
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_UnknownServiceCampaignFieldId_0x06_TestNegative``
     - Complete campaign binary whose single service-campaign field carries an unknown field id (0x06). The mock sets `num_campaigns`/per-campaign counts to non-zero so execution reaches the deserialize path. Note: the deserializers are not passed `ffs_data_size`, so there is no offset/length bounds validation; this payload exercises the unknown-field-id default path rather than genuine truncation detection.
     - The unknown field id hits the `DeserializeServiceCampaignData` switch default and returns NOT_OK; the parser unwinds safely (cached campaign count reset to 0 and the allocation freed) without reading beyond the provided fields.
   * - 23
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_UnknownServiceCampaignFieldId_TestNegative``
     - Companion to the 0x06 case above: the single service-campaign field carries a far-out-of-range unknown field id (0xFF) instead of the adjacent-to-valid 0x06, confirming the `DeserializeServiceCampaignData` switch default rejects any unrecognised id (not just one specific value). The mock sets counts non-zero so the deserialize path is reached.
     - Parser handles the unrecognized field ID gracefully: the switch default returns NOT_OK and the cache is cleaned up (count reset to 0, allocation freed).
   * - 24
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_MalformedPayloadVariant_TestNegative``
     - Malformed campaign payload variant with a different field shape than the single-unknown-field cases (rows 22-23): a valid SERVICE_ID field followed by an unknown field id (0xFF), so a genuine field is parsed before the malformed one is rejected. The mock sets counts non-zero so the deserialize path is reached. As with those cases, there is no `ffs_data_size` bounds validation; this exercises mid-record unknown-field rejection, not truncation detection.
     - The valid field is parsed and the subsequent unknown field id hits the switch default (NOT_OK); the parser handles the mid-record failure safely and exits without crash.
   * - 25
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_TrailingCampaignDataDetected_TestNegative``
     - Structurally valid single-campaign payload with one extra trailing byte appended after the last parsed field.
     - The post-parse guard detects ``offset != f_campaign_binary_data_size``, returns NOT_OK, skips global cache commit (`memcpy_s` not called), and cleanup leaves no cached campaigns.
   * - 26
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_NoTrailingCampaignData_ExactOffset_TestPositive``
     - Matching minimal valid single-campaign payload with no trailing bytes.
     - Parse completes with exact offset match, returns OK, commits parsed data to cache, and enhanced segmented service 100 is discoverable.
   * - 27
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_PromoWithoutMatchingProfiles_TestPositive``
     - Parses the schema-2 combined raw binary with the restricted promo profile unmatched.
     - The global Hindi block is cached and retrievable after the input binary has been freed; service campaign remains cached.
   * - 28
     - Parameterized ``CSCAMPAIGN_GetPromoTextInfo_ParsedCampaignSelection_TestPositive`` (12 cases)
     - Fetches supported-language localized data, English fallback, profile matches, global scope, last active second and restricted profile intervals.
     - Each positive case returns exact non-NULL text bytes, language code, length and expected display flags.
   * - 29
     - Parameterized ``CSCAMPAIGN_GetPromoTextInfo_IneligibleSelection_TestNegative`` (6 cases)
     - Covers before-start, exact global end, after-end and empty/nonmatching applicable profiles.
     - Returns NOT_OK with cleared text and length; service campaign cache is preserved.
   * - 30
     - Parameterized ``CSCAMPAIGN_GenerateSegmentedServiceList_InvalidOptionalPromo_TestNegative`` (29 cases)
     - Mutates promo count, block sizes, mandatory times, fields, localized text lengths, profile counts and trailing bytes, including errors after a valid first block.
     - Optional content failure does not discard valid service-campaign data or expose partially parsed promo text.
   * - 31
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_NoOptionalPromo_TestPositive``
     - Loads campaign-only binaries for schema 1 and schema 2.
     - Both supported schemas parse successfully; no promo profile reads occur and no promo text is returned.
   * - 32
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_RamPromo_TestPositive``
     - Loads the combined schema-2 campaign and promo binary from RAM storage.
     - Real parser caches Hindi text and service data; retrieval remains valid after input release.
   * - 33-39
     - Promo profile and cache lifecycle tests (7 cases)
     - Covers adding/removing profiles, explicit profile-driven re-population, cached-profile retrieval without a storage reread, profile storage failures, newer campaign without promo, and payload replacement.
     - A getter uses the matched-block cache from the last parse/re-population; explicit re-population applies profile changes. New campaign data replaces old promo while service campaign data remains intact.
   * - 40
     - Parameterized ``CSCAMPAIGN_GenerateSegmentedServiceList_InvalidPromoFraming_TestPositive`` (9 cases)
     - Corrupt schema-2 optional promo tag/header, payload size, or truncate/omit optional promo bytes.
     - Invalid optional promo is discarded; valid service-campaign data remains cached and promo retrieval returns NOT_OK with empty text.
   * - 40b
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_SchemaOneWithPromoTag_TestNegative``
     - Append a promo block to a schema-1 campaign, where the promo format is unsupported.
     - Campaign is rejected and no service-campaign cache is committed.
   * - 41-49
     - Promo allocation, empty payload, profile/language capacity and getter dependency tests (9 cases)
     - Covers promo allocation failure, zero blocks, zero/max profile IDs, max blocks/languages, NULL language, profile-read failure and unavailable current time.
    - Valid service-campaign data is retained when optional promo allocation fails; getter errors return empty text as specified.
   * - 50
     - Parameterized ``CSCAMPAIGN_GenerateSegmentedServiceList_PromoRequiredTimes_TestNegative`` (4 cases)
     - Checks blocks missing both/start/end time and a valid textless block.
     - Required-time validation rejects malformed promo content; valid textless content exposes no promo text.
   * - 51
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_SchemaTwoPromoThenSchemaOneClearsPromo_TestPositive``
     - Loads schema 2 with active promo and then a newer schema-1 campaign-only binary.
     - Hindi promo is returned before replacement; schema 1 is committed and the old promo returns NOT_OK afterwards.
   * - 52
     - ``CSCAMPAIGN_GenerateSegmentedServiceList_MalformedNewPromoClearsPreviousCache_TestPositive``
     - After valid promo is cached, loads newer schema-2 campaigns with a corrupted promo tag and an invalid payload size.
     - Each newer service campaign is committed, the previous promo cache is freed/reset, and promo retrieval returns NOT_OK with empty text.

**Total Test Cases: 108 expanded cases**

Test count: 47 standalone test bodies plus 61 parameterized instances. The promo
suite contributes 21 standalone tests and 61 parameterized instances (82 total).
