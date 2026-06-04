Test Case Documentation for storage_apiTest.cpp
---------------------------------------------------------

This document provides a detailed summary of the L1 unit test cases implemented
in the ``storage_apiTest.cpp`` file. The test cases validate
``STORAGE_API_GetPAITTransponderListVersionInfo`` and ``STORAGE_API_PutPAITTransponderListVersionInfo`` in
``engine/storage_util/src/storage_api.c``.

Test Suite Overview
===================

The test suite focuses on the two new public API functions for Transponder List
version info, with comprehensive NULL parameter and functional coverage:

- **4 Negative Tests**: NULL pointer parameter validation and NVRAM failure
  paths for ``STORAGE_API_GetPAITTransponderListVersionInfo`` and
  ``STORAGE_API_PutPAITTransponderListVersionInfo``
- **8 Positive Tests**: PAIT version, application main version, application
  minor version, and parse_status field write and read-back
- **API Coverage**: STORAGE_API_GetPAITTransponderListVersionInfo (6 tests),
  STORAGE_API_PutPAITTransponderListVersionInfo (6 tests)

Test Case Details
=================

.. list-table::
   :widths: 5 45 35 15
   :header-rows: 1

   * - S.No.
     - Test Case ID
     - Description
     - Result
   * - 1
     - STORAGE_API_GetPAITTransponderListVersionInfo_NullParamTestNegative
     - Verify ILLEGAL_PARAMETER returned for NULL pointer, no NVRAM read
     - Pass
   * - 2
     - STORAGE_API_PutPAITTransponderListVersionInfo_NullParamTestNegative
     - Verify ILLEGAL_PARAMETER returned for NULL pointer, no NVRAM write
     - Pass
   * - 3
     - STORAGE_API_PutPAITTransponderListVersionInfo_WritePAITVersionTestPositive
     - Write PAIT version (0x01) via PutPAITTransponderListVersionInfo, verify OK
     - Pass
   * - 4
     - STORAGE_API_GetPAITTransponderListVersionInfo_ReadPAITVersionTestPositive
     - Write then read PAIT version (0x02), verify field round-trip
     - Pass
   * - 5
     - STORAGE_API_PutPAITTransponderListVersionInfo_WriteAppVersionTestPositive
     - Write app_major_version (0x03) via PutPAITTransponderListVersionInfo, verify OK
     - Pass
   * - 6
     - STORAGE_API_GetPAITTransponderListVersionInfo_ReadAppVersionTestPositive
     - Write then read app_major_version (0x04), verify field round-trip
     - Pass
   * - 7
     - STORAGE_API_PutPAITTransponderListVersionInfo_WriteMinorVersionTestPositive
     - Write app_minor_version (0x05) via PutPAITTransponderListVersionInfo, verify OK
     - Pass
   * - 8
     - STORAGE_API_GetPAITTransponderListVersionInfo_ReadMinorVersionTestPositive
     - Write then read app_minor_version (0x06), verify field round-trip
     - Pass
   * - 9
     - STORAGE_API_PutPAITTransponderListVersionInfo_WriteParseStatusTestPositive
     - Write parse_status (0x02) via PutPAITTransponderListVersionInfo, verify OK
     - Pass
   * - 10
     - STORAGE_API_GetPAITTransponderListVersionInfo_ReadParseStatusTestPositive
     - Write then read parse_status (0x03), verify field round-trip
     - Pass
   * - 11
     - STORAGE_API_GetPAITTransponderListVersionInfo_NvramFailTestNegative
     - Verify ERROR propagated when NVRAM_GetPAITTransponderListVersionInfo fails
     - Pass
   * - 12
     - STORAGE_API_PutPAITTransponderListVersionInfo_NvramFailTestNegative
     - Verify ERROR propagated when NVRAM_PutPAITTransponderListVersionInfo fails
     - Pass

Total: 12 tests
