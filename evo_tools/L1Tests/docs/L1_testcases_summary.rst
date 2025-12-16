EVO Platform L1 Test Cases Summary
===================================

This document provides a summary of the L1 test cases for various components within the EVO platform. Parameterized test suites are counted individually.

Component Summary Table
-----------------------

The following table provides a quick overview of all components and their test case counts:

.. list-table::
   :widths: 50 50
   :header-rows: 1

   * - Component Name
     - Test Case Count
   * - AppEngine
     - 177
   * - Core_4_0
     - 164
   * - Data_Provider
     - 10
   * - EpgEngine
     - 32
   * - HDI_CDI_SHIM_2_0
     - 27
   * - MH_NOTIFICATION_SERVICES
     - 39
   * - player
     - 3
   * - Processes
     - 61
   * - qt_glue
     - 30
   * - qt_plugins
     - 28
   * - **Total**
     - **571**

.. contents::
   :depth: 2
   :local:

.. _appengine_component_l1_testcases_summary:

AppEngine Component L1 Test cases Summary 
-------------------------------------------------------

This section summarizes the test cases implemented in the AppEngine component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Cases File Summary
   * - commercialiconTest.cpp
     - 52
     - This test suite covers initialization, event handling, error handling, file operations, service logo updates, output validation, and callback/timer logic for the Commercial Icon module.
   * - periodicrebootTest.cpp
     - 42
     - This test suite verifies the periodic reboot functionality, including initialization, handler registration, reboot reason handling, AMS integration, NVRAM interaction, and various scenarios related to reboot reasons and system integration.
   * - epgadsTest.cpp
     - 44
     - This test suite validates the EPG Ads module, covering ad acquisition, ad asset retrieval by zone ID and asset ID, asset list management, ad persistence, callback registration, event handling (acquisition and auto ad events), standby mode handling, resolution changes, and splash screen display with comprehensive error handling and success scenarios.
   * - csprofileTest.cpp
     - 9
     - This test suite targets channel segmentation profile generation, covering profile data handling, STB attribute population, profile matching logic, error handling, and NVRAM interaction.
   * - dvbsimTest.cpp
     - 18
     - This test suite validates SI table load status management, initialization and retrieval, error handling, boundary conditions, and interaction with SDBM.
   * - dvbsim_newTest.cpp
     - 4
     - This test suite focuses on BAT update processing, error handling, broadcaster list update, and integration with other components.
   * - owrparserTest.cpp
     - 8
     - This test suite targets the OWRParser, covering memory allocation, SE query API interaction, filtering logic, output count management, and resource management.

**Total AppEngine Component Test Cases: 177**

.. _core_4_0_component_l1_testcases_summary:

Core_4_0 Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the test cases implemented in the Core_4_0 component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Case File Summary
   * - compctrlTest.cpp
     - 47
     - This test suite verifies the component control module, including actions related to component selection, enabling/disabling, CA system management, language enquiry, audio type enquiry, timeout handling, audio resource management, and callback logic.
   * - vc_vskTest.cpp
     - 94
     - This comprehensive test suite covers the voice skill management component, including skill enablement/disablement, HTTP request/response handling, MQTT notification processing, state management, error handling, memory management, RNC interaction, and access token management.
   * - apisvmTest.cpp
     - 23
     - This test suite validates the API SVM (Service Virtualization Management) component, focusing on service status, component status retrieval, IP handler invocation, decoding component information, digital audio output preference configuration (including HDMI, PCM, AC3, AC3_PLUS formats), AUTO_EDID support scenarios, parameter validation, and comprehensive error handling.

**Total Core_4_0 Component Test Cases: 164**

.. _data_provider_component_l1_testcases_summary:

Data_Provider Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the test cases implemented in the Data_Provider component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Case File Summary
   * - service_apiTest.cpp
     - 10
     - This test suite validates the Service API, focusing on EPG service info retrieval, valid and null input handling, error handling, output parameter validation, and multiple call scenarios.

**Total Data_Provider Component Test Cases: 10**

.. _epgengine_component_l1_testcases_summary:

EpgEngine Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the test cases implemented in the EpgEngine component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Case File Summary
   * - natsiTest.cpp
     - 8
     - This test suite validates the NATSI_natGetSITableLoadStatus function, covering table load status verification, API interaction, error handling, JNI environment handling, input validation, and multiple call scenarios.
   * - natqrcodeTest.cpp
     - 24
     - This test suite covers initialization, QR code request handling, listener management, canvas reference operations, shutdown procedures, error handling, callback registration and validation, and boundary conditions for the QR Code module.

**Total EpgEngine Component Test Cases: 32**

.. _hdi_cdi_shim_2_0_component_l1_testcases_summary:

HDI_CDI_SHIM_2_0 Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the test cases implemented in the HDI_CDI_SHIM_2_0 component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Case File Summary
   * - shim_audioTest.cpp
     - 27
     - This test suite focuses on audio resource management, initialization, audio control, error handling, invalid inputs, and conditional compilation scenarios.

**Total HDI_CDI_SHIM_2_0 Component Test Cases: 27**

.. _mh_notification_services_component_l1_testcases_summary:

MH_NOTIFICATION_SERVICES Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the test cases implemented in the MH_NOTIFICATION_SERVICES component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Case File Summary
   * - appengtmsTest.cpp
     - 34
     - This test suite covers APPENGINE_TMS initialization, VWS event handling, WiFi status handling, Bmail status handling, Commercial Icon Info handling, error handling, and RNC interaction.
   * - clienteventlistenerTest.cpp
     - 5
     - This test suite validates event listener registration, handling of registration failures, parameter validation, and specific target ID scenarios.

**Total MH_NOTIFICATION_SERVICES Component Test Cases: 39**

.. _processes_component_l1_testcases_summary:

Processes Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the test cases implemented in the Processes component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Case File Summary
   * - mainTest.cpp
     - 61
     - This test suite verifies NSEventsListener_CB function, covering signal lost/lock, service list/logo updates, TDT/TOT updates, record stopped, CA status, device info, ping status, conflict events, interactive app, MGW client status, WiFi/network status, standby events, Bluetooth events, RCU OTA, signal quality/status, system/device/disk status, settings/reminder/bmail events, DCSS/network scan, CA card config, new program/provision/customer info/battery status, tune to broadcaster, QR code/watermark/VWS/commercial icon info, and negative scenarios.

**Total Processes Component Test Cases: 61**

.. _qt_glue_component_l1_testcases_summary:

qt_glue Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the test cases implemented in the qt_glue component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Case File Summary
   * - EvoPlatform_apiTest.cpp
     - 30
     - This test suite validates EvoPlatform API functions, including household ID management, commercial icon info retrieval, VWS event notifications, audio resource management, battery status notifications, error handling, and edge cases.

**Total qt_glue Component Test Cases: 30**

.. _qt_plugins_component_l1_testcases_summary:

qt_plugins Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the test cases implemented in the qt_plugins component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Case File Summary
   * - commercial_icon_infoTest.cpp
     - 6
     - This test suite validates commercial icon info retrieval, handling of successful/failed API calls, empty/max/min values, and maximum length strings.
   * - ott_bundle_infoTest.cpp
     - 6
     - This test suite validates OTT bundle info, app launch allowed/denied scenarios, denial reasons, empty app names, reporting launch failure events, and data validation.
   * - signalqualityTest.cpp
     - 4
     - This test suite validates signal quality retrieval, handling of successful/failed API calls, tuner lock status, boundary conditions, and maximum values.
   * - standbyTest.cpp
     - 12
     - This test suite validates standby functionality, autostandby settings retrieval/setting, power state management, error handling, and boundary conditions.

**Total qt_plugins Component Test Cases: 28**

.. _player_component_l1_testcases_summary:

player Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the test cases implemented in the player component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Cases File Summary
   * - uplayerTest.cpp
     - 3
     - This test suite contains basic parameter validation tests for the PLAYER_StartSession function, focusing on null pointer handling, empty content ID validation, and various context ID scenarios without mocking internal implementation details.

**Total player Component Test Cases: 3**

Total Test Case Count
---------------------
Total test case count is 571.
