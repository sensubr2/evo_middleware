EVO Platform L1 Test Cases Summary
===================================

This document provides a summary of the L1 test cases for various components within the EVO platform.  Parameterized test suites are counted individually.

.. contents:: Table of Contents
   :depth: 2

AppEngine Component L1 Test cases Summary 
-------------------------------------------------------

This section summarizes the test cases implemented in `@periodicrebootTest.cpp`, which focuses on the periodic reboot functionality.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Cases File Summary
   * - PeriodicRebootTest.cpp
     - 24
     - This test suite verifies the periodic reboot functionality, including initialization, handler registration, and various scenarios related to reboot reasons and AMS interaction.


Core_4_0 Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the test cases implemented in `@compctrlTest.cpp`, `@vc_vskTest.cpp`, and `@apisvmTest.cpp`.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Case File Summary
   * - compctrlTest.cpp
     - 47
     - This test suite verifies the component control module, including actions related to component selection, enabling/disabling, CA system management, language enquiry, audio type enquiry, and timeout handling.
   * - vc_vskTest.cpp
     - 94
     - This comprehensive test suite covers the voice skill management component, encompassing skill enablement/disablement, HTTP request/response handling, MQTT notification processing, state management, error handling, RNC interaction, and access token management.  Each parameterized test is counted separately.
   * - apisvmTest.cpp
     - 16
     - This test suite validates the API SVM (Service Virtualization Management) component, focusing on service status, component status retrieval, and IP handler invocation during manual tuning.

EpgEngine Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the test cases implemented in `@natsiTest.cpp`.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Case File Summary
   * - natsiTest.cpp
     - 8
     - This test suite validates the NATSI_natGetSITableLoadStatus function, covering scenarios such as successful table loading, table not loaded, error conditions, invalid input, null JNI environment, null siTableId, large siTableId, and multiple calls with different siTableId IDs.
 
Total Test Case Count
---------------------
Total test case count is 189.


