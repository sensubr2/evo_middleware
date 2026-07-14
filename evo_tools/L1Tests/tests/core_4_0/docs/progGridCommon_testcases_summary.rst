ProgGridCommon Test Cases Documentation
=======================================

This document provides detailed documentation for the test cases implemented in
``progGridCommonTest.cpp``.

Component Under Test
--------------------

* **Component:** Core_4_0 CDB Programme Grid Common
* **Source File:** ``proggrid_common.c``
* **Test File:** ``progGridCommonTest.cpp``

Test Suite Overview
-------------------

This test suite validates the public functions from ``proggrid_common.c``
covering 64-bit row-id generation via ``CDB_PG_GenerateRowId`` (correct
bit-field packing, large service-index encoding with
CDB_EXTENDED_SERVICES_SUPPORT, and all-zero boundary case) and subtable-event
deletion via ``CDB_PG_DiscardSubtableEvents`` (successful DB step, step-failure
error propagation, and BindInt64 failure resilience).

Test Case Details
-----------------

.. list-table::
   :widths: 5 40 35 20
   :header-rows: 1

   * - Sr.No.
     - Test Case Name
     - Scenarios Covered
     - Expected Result
   * - 1
     - ``CDB_PG_GenerateRowId_LargeServiceIndex_TestPositive``
     - With CDB_EXTENDED_SERVICES_SUPPORT, service_ref_index=1024 (>1023)
       sets bit 31 in the 64-bit key; value that would be silently discarded
       under the original 10-bit mask is correctly encoded.
     - ``key == 0x80000000LL``
   * - 2
     - ``CDB_PG_GenerateRowId_ValidInputs_TestPositive``
     - storage_bit=1, service_ref_index=1, etime=100, day_offset=1;
       all four bit-field regions packed into the composite 64-bit key.
     - ``key == 0x00260064``
   * - 3
     - ``CDB_PG_GenerateRowId_AllZeroInputs_TestPositive``
     - All inputs zero; every mask operation results in zero;
       boundary case confirming no residual bits in key.
     - ``key == 0``
   * - 4
     - ``CDB_PG_DiscardSubtableEvents_StepSucceeds_TestPositive``
     - One day configured, non-NULL delete statement; Reset, two
       DBENGINE_API_BindInt64 calls (service-index bounds), three
       DBENGINE_API_BindInt calls and Step (→DONE) all invoked in sequence.
     - ``OK``
   * - 5
     - ``CDB_PG_DiscardSubtableEvents_StepFails_TestNegative``
     - One day configured; Step returns DBENGINE_API_STATUS_ERROR;
       function calls Reset a second time to clean up and propagates
       the internal error code.
     - ``E_CDB_INTERNAL_ERROR``
   * - 6
     - ``CDB_PG_DiscardSubtableEvents_BindInt64Fails_TestNegative``
     - BindInt64 for the FIRST_ELEMENT (lower service-index bound) returns
       ERROR; function logs the error and continues — remaining BindInt64,
       all BindInt calls and Step (→DONE) are still invoked; delete
       sequence completes normally.
     - ``OK``

**Total progGridCommon Test Cases: 6**
