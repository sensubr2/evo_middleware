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

- **2 Negative Tests**: NULL pointer parameter validation for
  ``STORAGE_API_GetPAITTransponderListVersionInfo`` and ``STORAGE_API_PutPAITTransponderListVersionInfo``
- **4 Positive Tests**: PAIT version write, PAIT version read-back,
  application version write, application version read-back
- **API Coverage**: STORAGE_API_GetPAITTransponderListVersionInfo (3 tests),
  STORAGE_API_PutPAITTransponderListVersionInfo (3 tests)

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
     - Write app version (0x03) via PutPAITTransponderListVersionInfo, verify OK
     - Pass
   * - 6
     - STORAGE_API_GetPAITTransponderListVersionInfo_ReadAppVersionTestPositive
     - Write then read app version (0x04), verify field round-trip
     - Pass

Total: 6 tests
