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
     - 7
     - 7
     - 0
     - 100%
     - 🟢 PASS
   * - **Total**
     - **7**
     - **7**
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
     - 7
     - This L2 test suite validates the storage_util component integration with NVRAM subsystem. Tests cover API parameter validation (NULL pointer checks), component integration paths (storage_api → NVRAM layer), memory handling with different structure instances, return value consistency, multiple call scenarios, structure size validation, and basic execution validation. Tests use definite expected return values with proper assertions.

**Total storage_util Component Test Cases: 7**

**Detailed Documentation:**

For detailed test case information, build configuration, test execution results, and coverage analysis, see:

- Component Overview: ``evo_tools/L2Tests/tests/storage_util/docs/index.rst``
- Detailed Test Cases: ``evo_tools/L2Tests/tests/storage_util/docs/storage_util_testcases_summary.rst``
