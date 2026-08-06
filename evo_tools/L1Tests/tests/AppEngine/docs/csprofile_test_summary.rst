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
     - Profile binary data contains 17 `CS_PROFILE_ATTRIBUTE_BITNUMBERAND` entries exceeding `MAX_NUM_BIT_ATTRIBUTES` (16). The bounds check added by the fix breaks out of the parse loop before writing to `pb_list_data[16]` (out-of-bounds index).
     - Parse terminates safely after 16 entries; no buffer overflow; profile not added to applicable list; memory freed.
   * - 13
     - ``CSPROFILE_GenerateProfileIdList_CaServiceIdAndOppvOutputSizeZeroTestPositive``
     - Profile has one `CS_PROFILE_ATTRIBUTE_CASERVICE_ID_AND` with an ID above 4095 (triggering the OPPV table path). `ENGAPIVideoguardGetOPPVTable` returns `OK` but with `output_data_size = 0`. The fix causes the while-loop to break immediately instead of looping indefinitely.
     - While-loop exits on `output_data_size == 0`; profile count stored as 0; memory freed; no infinite loop.
   * - 14
     - ``CSPROFILE_GenerateProfileIdList_CaServiceIdOrOppvOutputSizeZeroTestPositive``
     - Profile has one `CS_PROFILE_ATTRIBUTE_CASERVICE_ID` (OR logic) with an ID above 4095 (triggering the OPPV table path). `ENGAPIVideoguardGetOPPVTable` returns `OK` but with `output_data_size = 0`. The combined condition causes the while-loop to break immediately.
     - While-loop exits on `output_data_size == 0`; profile count stored as 0; memory freed; no infinite loop.
   * - 15
     - ``CSPROFILE_GenerateProfileIdList_CaServiceIdOrOppvCaServiceIdZeroTestPositive``
     - Profile has one `CS_PROFILE_ATTRIBUTE_CASERVICE_ID` (OR logic) with an ID above 4095 (triggering the OPPV table path). `ENGAPIVideoguardGetOPPVTable` returns `OK` with a non-zero `output_data_size`, but the output buffer is zeroed, yielding `ca_service_id = 0`. The fix causes the while-loop to break on the `ca_service_id == 0` check.
     - While-loop exits on `ca_service_id == 0`; profile count stored as 0; memory freed; end-of-OPPV-slot termination works correctly.
   * - 16
     - ``CSPROFILE_GenerateProfileIdList_CaServiceIdAndOppvCaServiceIdZeroTestPositive``
     - Profile has one `CS_PROFILE_ATTRIBUTE_CASERVICE_ID_AND` (AND logic) with an ID above 4095 (triggering the OPPV table path). `ENGAPIVideoguardGetOPPVTable` returns `OK` with a non-zero `output_data_size`, but the output buffer is zeroed, yielding `ca_service_id = 0`. The fix causes the while-loop to break on the `ca_service_id == 0` check in the AND path.
     - While-loop exits on `ca_service_id == 0`; profile count stored as 0; memory freed; end-of-OPPV-slot termination works correctly in the AND path.
   * - 17
     - ``CSPROFILE_GetApplicableProfiles_DataNotReadyTestNegative``
     - ``CSPROFILE_GenerateProfileIdList`` is called with ``CSUTIL_GetProfileFileData`` returning ``NOT_OK`` to ensure ``f_cs_profile_data_status`` is ``CS_PROFILE_DATA_STATUS_NOT_AVAILABLE``. Then ``CSPROFILE_GetApplicableProfiles`` is called.
     - Returns ``ERROR`` because profile data status is not ready. Validates PR fix: ``memcpy_s`` dest-size correction in ``CSPROFILE_GetApplicableProfiles`` (EVOLUTION-484) is safe when guard returns early.
   * - 18
     - ``CSPROFILE_GetProfileFileInfo_BothNullParamsTestNegative``
     - Both ``version`` and ``file_name`` output parameters are ``NULL``.
     - Returns ``NOT_OK`` without dereferencing either pointer. Validates the
       NULL-parameter guard corrected in commit 2b35489a: the
       ``if (NULL != version || NULL != file_name)`` condition evaluates to
       ``false`` when both are ``NULL``, so the else branch returns ``NOT_OK``.
   * - 19
     - ``CSPROFILE_GetApplicableProfiles_NullListTestNegative``
     - ``CSPROFILE_GetApplicableProfiles`` is called with a ``NULL`` output
       list pointer. This validates the NULL guard added in commit 1914cc030:
       ``if (NULL == list) { return ERROR; }``. No external functions
       (``CSUTIL_GetProfileFileData``, ``memcpy_s``) are called.
     - Returns ``ERROR`` immediately without dereferencing the pointer and
       without making any external API calls. The ``memcpy_s`` dest-size fix
       (``sizeof(list->profile_ids)`` instead of
       ``EPGE_NV_MAX_CS_APPLICABLE_PROFILES``) in the same commit is also
       exercised safely on the data-ready path by tests 5, 8, and 9.
