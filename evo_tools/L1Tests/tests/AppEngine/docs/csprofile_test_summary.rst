CSProfile Unit Test Cases Documentation
=======================================

This document provides detailed documentation for the unit test cases implemented in `csprofileTest.cpp`. It includes descriptions of the test scenarios, use cases, and the expected results for each test case.

Component Under Test
--------------------

*   **Component:** Channel Segmentation Profile (CSProfile)
*   **Source File:** `csprofile.c`
*   **Test File:** `csprofileTest.cpp`

Test Suite Overview
-------------------

The test suite for `csprofile` primarily targets the `CSPROFILE_GenerateProfileIdList` function. This function is responsible for generating a list of applicable channel segmentation profile IDs by processing profile data (typically from a binary file) and considering various STB attributes. The tests aim to ensure the robustness and correctness of this process by covering:

The current checked-in suite comprises 26 active test cases in total.

*   **Profile Data Handling:**
    *   Successful retrieval and parsing of profile data.
    *   Handling of errors during profile data retrieval (e.g., file not found, read errors).
    *   Handling of empty or zero-sized profile data.
    *   Validation of profile file structure, including header and record types.
    *   Correct parsing of different profile versions and attributes.
*   **STB Attribute Population:**
    *   Successful retrieval of STB attributes (e.g., card status, ZIP code, bouquet ID).
    *   Handling of scenarios where STB attributes are unavailable (e.g., card removed).
*   **Profile Matching Logic:**
    *   Correct identification of applicable profiles based on matching STB attributes with profile criteria.
    *   Handling cases with one applicable profile, multiple applicable profiles, and no applicable profiles.
*   **Error Handling and Resource Management:**
    *   Graceful handling of errors from dependent modules/APIs (e.g., `CSUTIL_GetProfileFileData`, `APPBASE_Malloc`).
    *   Proper memory management, ensuring allocated memory is freed, especially in error paths.
*   **NVRAM Interaction:**
    *   Correctly storing the generated profile ID list and profile version information into NVRAM.
    *   Retrieving existing channel segmentation info from NVRAM.

Test Case Details
-----------------

The following table provides a detailed breakdown of the test cases, their objectives, scenarios covered, and expected outcomes.

.. list-table::
   :widths: 5 50 55 40
   :header-rows: 1

   * - Sr.No.
     - Test Case/Test Suite Name
     - Scenarios covered
     - Expected Result
   * - 1
     - ``CSPROFILE_GenerateProfileIdList_GetProfileFileDataErrorTestNegative``
     - `CSUTIL_GetProfileFileData` returns `NOT_OK`.
     - Function exits; `ENGAPIVideoguardGetCardStatus` not called.
   * - 2
     - ``CSPROFILE_GenerateProfileIdList_GetProfileFileDataEmptyTestNegative``
     - `CSUTIL_GetProfileFileData` returns `OK` but with `ffs_data_size = 0`.
     - Function exits; `ENGAPIVideoguardGetCardStatus` not called.
   * - 3
     - ``CSPROFILE_GenerateProfileIdList_ParseProfileFileInvalidRecordTypeTestNegative``
     - Profile data contains an invalid record type in the header, causing `ParseProfileFile` to fail.
     - Error handled; `ENGAPIVideoguardGetCardStatus` not called; profile binary data freed.
   * - 4
     - ``CSPROFILE_GenerateProfileIdList_PopulateStbAttributeInfoCardRemovedTestNegative``
     - `PopulateStbAttributeInfo` fails due to card removal (`CA_CARD_REMOVED`). Profile data is valid and parsed.
     - Error handled; `STORAGE_API_GetChannelSegmentationInfo` not called; profile binary data freed.
   * - 5
     - ``CSPROFILE_GenerateProfileIdList_HappyPathOneProfileTestPositive``
     - All API calls succeed. Valid profile data with one matching profile (ID 100). New profile version.
     - Applicable profile list contains one profile (ID 100). NVRAM updated with count 1, ID 100, and new version. Memory freed.
   * - 6
     - ``CSPROFILE_GenerateProfileIdList_ParseProfileFileMallocFailsTestNegative``
     - `APPBASE_Malloc` fails during `ParseProfileFile` (for `profile_attribute_data`).
     - Memory allocation error handled; `ENGAPIVideoguardGetCardStatus` not called; memory freed.
   * - 7
     - ``CSPROFILE_GenerateProfileIdList_ParseProfiletAttributesMallocFailsTestNegative``
     - `APPBASE_Malloc` fails during `ParseProfiletAttributes` (for bouquet ID list within a profile attribute).
     - Memory allocation error handled; relevant memory freed.
   * - 8
     - ``CSPROFILE_GenerateProfileIdList_NoApplicableProfilesTestPositive``
     - All API calls succeed. Valid profile data, but no profiles match STB attributes (e.g., bouquet ID mismatch).
     - Applicable profile list is empty. NVRAM updated with profile count 0 and correct version. Memory freed.
   * - 9
     - ``CSPROFILE_GenerateProfileIdList_MultipleApplicableProfilesTestPositive``
     - All API calls succeed. Valid profile data with multiple matching profiles (IDs 100, 200).
     - Applicable profile list contains two profiles (IDs 100, 200). NVRAM updated with count 2, IDs 100, 200, and correct version. Memory freed.
   * - 10
     - ``CSPROFILE_HandleStbAttributeUpdate_CardNotReadyTestNegative``
     - Card status is `CA_CARD_REMOVED` when `CSPROFILE_HandleStbAttributeUpdate` is called with `CS_PROFILE_ATTRIBUTE_ZIP_CODE`. The STB attribute info is not yet populated so the function should exit before comparing attributes.
     - Function returns early; no attribute comparison; timer not started.
   * - 11
     - ``CSPROFILE_HandleStbAttributeUpdate_ZipCodeUnchangedNoUpdateTestPositive``
     - Card is ready. `ENGAPIVideoguardGetZipCode` returns the same 8-byte zip code ("123456\0\0") that is already stored in `f_attribute_info`. The comparison uses the full `MAX_ZIPCODE_STRING_LENGTH` (8 bytes), so no change is detected.
     - `memcmp` detects no change; attribute update timer NOT started; function returns without scheduling re-evaluation.
   * - 12
     - ``CSPROFILE_GenerateProfileIdList_ParseProfileBitNumberAndOverflowTestNegative``
     - Profile binary data contains 17 `CS_PROFILE_ATTRIBUTE_BITNUMBERAND` entries exceeding `MAX_NUM_BIT_ATTRIBUTES` (16). Exercises the `BITNUMBERAND` overflow guard in `ParseProfiletAttributes`.
     - Parse terminates safely after 16 entries; no buffer overflow; profile not added to applicable list; memory freed.
   * - 13
     - ``CSPROFILE_GenerateProfileIdList_InvalidSchemaTestNegative``
     - Profile binary has a valid `record_type` (``0xFA``) but an invalid `schema` byte (``0x02`` instead of ``0x01``). The `APPLICABLE_PROFILE` macro fails; `ParseProfileFile` returns `NOT_OK`.
     - `APPBASE_Malloc` not called; `memset_s` not called; binary freed once; `ENGAPIVideoguardGetCardStatus` not called.
   * - 14
     - ``CSPROFILE_GenerateProfileIdList_ZeroProfilesTestNegative``
     - Profile binary has a valid header but `num_profiles == 0`. `ParseProfileFile` resets the cache via `memset_s` and returns `NOT_OK` because there are no profiles to parse.
     - `APPBASE_Malloc` not called for profile-attribute data; module cache cleared; binary freed; `ENGAPIVideoguardGetCardStatus` not called.
   * - 15
     - ``CSPROFILE_GenerateProfileIdList_ZipCodeWrongLengthTestNegative``
     - Profile binary contains one profile with a ``ZIP_CODE`` attribute whose `string_len` is 4 instead of the required ``MAX_ZIPCODE_LENGTH`` (6). The length validation in `ParseProfiletAttributes` returns `NOT_OK`.
     - Two allocations made (profile-attribute array + zip_code sub-array); on the parse failure the production code sets ``num_profiles = profile_cnt + 1`` before calling ``FreeProfileDataMem``, so both the profile-attribute array and the zip_code sub-array are released (no leak); binary freed.
   * - 16
     - ``CSPROFILE_GenerateProfileIdList_PlatformTypeWrongLengthTestNegative``
     - Profile binary contains one profile with a ``PLATFORM_TYPE`` attribute whose `string_len` is 2 instead of the required ``MAX_PLATFORM_TYPE_LENGTH`` (4). The length validation in `ParseProfiletAttributes` returns `NOT_OK`.
     - Two allocations made (profile-attribute array + platform_type sub-array); same cleanup path as TC15 — ``num_profiles = profile_cnt + 1`` is set before ``FreeProfileDataMem``, so both the array and the platform_type sub-array are released (no leak); binary freed.
   * - 17
     - ``CSPROFILE_GenerateProfileIdList_InvalidAttributeTypeTestNegative``
     - Profile binary contains one profile with a ``PROFILE_ID`` attribute followed by an unknown attribute type (``0xFF``). The `default` case in `ParseProfiletAttributes` returns `NOT_OK`.
     - One allocation made (profile-attribute array only — no sub-array for unknown type); on the parse failure ``num_profiles = profile_cnt + 1`` is set before ``FreeProfileDataMem``, which frees the profile-attribute array; binary freed; ``ENGAPIVideoguardGetCardStatus`` not called.
   * - 18
     - ``CSPROFILE_GenerateProfileIdList_OtherAttributeParsedTestPositive``
     - Profile binary contains one profile with ``PROFILE_ID = 100`` and an ``OTHER`` attribute byte ``0x55`` (all four sub-fields — box resolution, dunning state, subscription state, box type — decode to their UNDEF sentinel values). Because all fields are UNDEF, `CompareAttributes` skips every check and profile 100 matches any STB.
     - Parse succeeds; one profile-attribute-data allocation; NVRAM updated with `profiles_count = 1`, `profile_version = TEST_PROFILEVERSION_14`, `profile_ids_list[0] = 100`; `CSPROFILE_GetApplicableProfiles` returns one profile (ID 100); binary freed.
   * - 19
     - ``CSPROFILE_GenerateProfileIdList_NullBinaryPointerFromCSUTIL_TestNegative``
     - `CSUTIL_GetProfileFileData` returns `OK` and a non-zero size but sets the profile-binary pointer to `NULL`.
     - Function exits safely through null-input handling; parsing is not attempted and no crash occurs.
   * - 20
     - ``CSPROFILE_GenerateProfileIdList_ZeroAttributesInBinary_TestPositive``
     - Crafts a valid profile binary (record_type ``0xFA``, schema ``0x01``, `num_profiles = 1`) whose single profile entry declares `num_attributes = 0` and `num_personal_bit = 0`. The valid header is accepted and `ParseProfiletAttributes` completes the zero-attribute entry without entering the attribute loop or allocating any per-attribute sub-array, so `ParseProfileFile` caches exactly one profile. STB attribute acquisition is then short-circuited by reporting the smart card as removed.
     - Parse succeeds and the zero-attribute profile is cached: `CSPROFILE_GetNumProfilesForTest() == 1`. Because the card is removed, STB attributes are not acquired, so the update status settles at `CS_PROFILE_STATUS_STB_ATTRIBUTES_NOT_AVAILALBE` (4) and the data status stays `CS_PROFILE_DATA_STATUS_NOT_AVAILABLE` (0); the profile binary buffer is freed.
   * - 21
     - ``CSPROFILE_GenerateProfileIdList_BitNumbersCountExceedsAllocatedBuffer_TestNegative``
     - Crafts a profile whose accumulated per-attribute ``num_item`` bit-number counts exceed the ``num_personal_bit`` allocation in ``ParseProfiletAttributes``.
     - Parser rejects the payload safely (NOT_OK), no applicable profile is cached, and allocated memory is released.
   * - 22
     - ``CSPROFILE_GenerateProfileIdList_NumAttributesAtCapacityMalformedFirstAttribute_TestNegative``
     - Crafts a profile with ``num_attributes = 255`` (capacity boundary for UBYTE) and an invalid first attribute type.
     - Parser rejects the malformed attribute immediately (NOT_OK); no profile cache population; allocated memory is released.
   * - 23
     - ``CSPROFILE_GenerateProfileIdList_BitNumberOrAndValuesAbove255_OverflowGuard_TestNegative``
     - Profile payload includes BITNUMBEROR values above 255 (16-bit reads) followed by BITNUMBERAND data that drives cumulative personal-bit item count beyond ``num_personal_bit``.
     - Overflow guard path returns NOT_OK; no profile is cached; cleanup is performed without out-of-bounds writes.
   * - 24
     - ``CSPROFILE_GenerateProfileIdList_TrailingProfileDataDetected_TestNegative``
     - Structurally valid single-profile payload plus an extra trailing byte.
     - ParseProfileFile detects ``offset != profile_binary_data_size``, returns NOT_OK, and cleans up parsed profile data.
   * - 25
     - ``CSPROFILE_GenerateProfileIdList_NoTrailingProfileData_ExactOffset_TestPositive``
     - Same minimal valid single-profile payload without trailing bytes.
     - ParseProfileFile reaches exact end-of-buffer (``offset == size``), parse succeeds, and one profile remains cached.
   * - 26
     - ``CSPROFILE_GenerateProfileIdList_DuplicatePlatformTypeAttribute_TestNegative``
     - Profile payload contains one valid ``PLATFORM_TYPE`` attribute followed by the same ``PLATFORM_TYPE`` tag again in the same profile.
     - ParseProfiletAttributes rejects the duplicate attribute tag before reusing the existing allocation, parsing fails with NOT_OK, and allocated profile data is cleaned up.

**Total Test Cases: 26**
