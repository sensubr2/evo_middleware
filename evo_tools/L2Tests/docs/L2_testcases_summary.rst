EVO Platform L2 Test Cases Summary
===================================

This document provides a summary of the L2 (Component-Level) test cases for various components within the EVO platform.

Component Summary Table
-----------------------

The following table provides a quick overview of all components and their test results:

.. list-table::
   :widths: 20 15 15 15 15 20
   :header-rows: 1

   * - Component
     - Total Tests
     - Passed
     - Failed
     - % of Pass
     - Status
   * - storage_util
     - 11
     - 11
     - 0
     - 100%
     - 🟢 PASS
   * - **Total**
     - **11**
     - **11**
     - **0**
     - **100%**
     - **🟢 ALL PASSING**

.. contents::
   :depth: 2
   :local:

.. _storage_util_component_l2_testcases_summary:

storage_util Component L2 Test cases Summary 
-------------------------------------------------------

This section summarizes the L2 component-level test cases implemented for the storage_util component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Cases File Summary
   * - storage_utilTest.cpp
     - 11
     - This L2 test suite validates the storage_util component integration with NVRAM subsystem using comprehensive positive and negative test cases. Tests cover: 4 negative tests (NULL pointer validation, backend read error, NVRAM request failure, NVRAM size query failure), 5 positive tests (valid NVRAM data retrieval, multiple consecutive calls, data retrieval integration, valid parameters execution, NVRAM_NvRamInit comprehensive client configuration), plus structure size validation and multi-mock infrastructure test. All tests use EXPECT_CALL mock setup per test and EXPECT_EQ with specific expected values following L2 best practices.

**Total storage_util Component Test Cases: 11**

**Detailed Documentation:**

For detailed test case information, build configuration, test execution results, and coverage analysis, see:

- Component Overview: ``evo_tools/L2Tests/tests/storage_util/docs/index.rst``
- Detailed Test Cases: ``evo_tools/L2Tests/tests/storage_util/docs/storage_util_testcases_summary.rst``
