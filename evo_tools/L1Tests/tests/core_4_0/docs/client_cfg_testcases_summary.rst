CLIENT_CFG Test Cases Documentation
====================================

This document provides detailed documentation for the test cases implemented in `client_cfgTest.cpp`. It includes descriptions of the test scenarios, use cases, and the expected results for each test case. This documentation covers the AUTO_STANDBY_REBOOT_CONFIG functionality tests.

Component Under Test
--------------------

*   **Component:** CLIENT_CFG (Client Configuration)
*   **Source File:** `client_cfg.c`
*   **Test File:** `client_cfgTest.cpp`
*   **Module:** core_4_0/mw_cfg

Test Suite Overview
-------------------

The test suite for `client_cfg` focuses on verifying the correct operation of the AUTO_STANDBY_REBOOT_CONFIG functionality within the core_4_0/mw_cfg module. This includes:

*   **Configuration Reading:** Testing the `Client_AutoStandRebootConfig` function's ability to correctly read configuration values from the config file.
*   **Optional Field Handling:** Validating that optional fields (MINIMUM_STB_RUN_TIME_CE and REBOOT_CONFIRMATION_TIMEOUT) are handled gracefully when missing from configuration.
*   **Backward Compatibility:** Ensuring existing configurations without new optional fields continue to work.
*   **Error Handling:** Verifying proper error handling for NULL pointer inputs.
*   **Configuration Structure Integrity:** Checking that all mandatory and optional fields are populated correctly from configuration.

Test Case Details
-----------------

The following table provides a detailed breakdown of the test cases, their objectives, scenarios covered, and expected outcomes.

.. list-table::
   :widths: 5 35 40 20
   :header-rows: 1

   * - Sr.No.
     - Test Case/Test Suite Name
     - Scenarios covered
     - Expected Result
   * - 1
     - ``positive_Client_AutoStandRebootConfig_AllFieldsRead``
     - Verify `Client_AutoStandRebootConfig` reads all fields (3 mandatory + 2 optional) correctly when present in configuration file.
       
       **Setup:**
       - Mock SYSTEMCONFIG_GetIntegerValue to return success for all fields
       - WAIT_TIME_IN_USER_STANDBY = 300 (5 minutes)
       - MINIMUM_STB_RUN_TIME = 36000 (10 hours)
       - MINIMUM_REBOOT_GUARD_TIME = 600 (10 minutes)
       - MINIMUM_STB_RUN_TIME_CE = 259200 (72 hours) - OPTIONAL
       - REBOOT_CONFIRMATION_TIMEOUT = 60 (1 minute) - OPTIONAL
       
       **Execute:**
       - Call Client_AutoStandRebootConfig with valid config pointer
       
       **Verify:**
       - Function returns OK
       - All mandatory fields populated correctly
       - All optional fields populated correctly
     - ``OK``
       
       All fields populated with expected values
   * - 2
     - ``positive_Client_AutoStandRebootConfig_OptionalFieldsMissing``
     - Verify `Client_AutoStandRebootConfig` handles missing optional fields gracefully and maintains backward compatibility.
       
       **Setup:**
       - Mock SYSTEMCONFIG_GetIntegerValue to return success for mandatory fields
       - Mock SYSTEMCONFIG_GetIntegerValue to return error for optional fields (MINIMUM_STB_RUN_TIME_CE and REBOOT_CONFIRMATION_TIMEOUT)
       - WAIT_TIME_IN_USER_STANDBY = 300
       - MINIMUM_STB_RUN_TIME = 36000
       - MINIMUM_REBOOT_GUARD_TIME = 600
       
       **Execute:**
       - Call Client_AutoStandRebootConfig with valid config pointer
       
       **Verify:**
       - Function returns OK (does not fail on missing optional fields)
       - Mandatory fields populated correctly
       - Optional fields remain at initialized value 0
     - ``OK``
       
       Mandatory fields populated, optional fields = 0
   * - 3
     - ``negative_Client_AutoStandRebootConfig_NullPointer``
     - Verify `Client_AutoStandRebootConfig` handles NULL pointer input correctly.
       
       **Setup:**
       - No mocks needed
       
       **Execute:**
       - Call Client_AutoStandRebootConfig with NULL pointer
       
       **Verify:**
       - Function returns ERROR
     - ``ERROR``

Configuration Structure
-----------------------

AUTO_STANDBY_REBOOT_CONFIG Structure Definition:

.. code-block:: c

   typedef struct AUTO_STANDBY_REBOOT_CONFIG_ {
       ULONG min_stb_run_time;                  /* Mandatory - Minimum STB runtime */
       ULONG min_wait_time_in_user_standby;     /* Mandatory - Wait time in user standby */
       ULONG min_guard_time_in_standby_reboot;  /* Mandatory - Guard time for reboot */
       ULONG min_stb_run_time_CE;               /* Optional - Minimum STB runtime in CE mode */
       ULONG reboot_confirmation_timeout;       /* Optional - Reboot confirmation timeout */
   } AUTO_STANDBY_REBOOT_CONFIG;

Configuration File Format:

.. code-block:: ini

   [AUTO_STANDBY_REBOOT_CONFIG]
   WAIT_TIME_IN_USER_STANDBY=300
   MINIMUM_STB_RUN_TIME=36000
   MINIMUM_REBOOT_GUARD_TIME=600
   # Optional fields - can be added if needed
   MINIMUM_STB_RUN_TIME_CE=259200
   REBOOT_CONFIRMATION_TIMEOUT=60

Test Implementation Notes
--------------------------

*   **Wildcard Handle Matching:** Tests use `_` (wildcard) matcher for the handle parameter in `SYSTEMCONFIG_GetIntegerValue` mocks to accommodate file handle caching.
*   **Simplified Mocking:** Tests focus on the function behavior and avoid mocking internal initialization details like `OSSemCreate`, `SYSTEMCONFIG_Init`, and `SYSTEMCONFIG_OpenFile`.
*   **Return Value Handling:** Tests use `SYSTEMCONFIG_STATUS_OK` macro instead of literal 0 to match the API's composite status type.
*   **Structure Definition:** The `AUTO_STANDBY_REBOOT_CONFIG` structure is defined directly in the test file with `extern "C"` linkage to avoid complex header dependencies.

Backward Compatibility
----------------------

*   **Full backward compatibility maintained:** Existing configuration files without optional fields will continue to work.
*   **No mandatory updates required:** Optional fields default to 0 if not present in configuration.
*   **Graceful degradation:** System functions normally with or without optional field values.

Coverage Summary
----------------

*   **Total Test Cases:** 3
*   **Positive Test Cases:** 2
*   **Negative Test Cases:** 1
*   **Code Coverage:** Configuration reading logic for AUTO_STANDBY_REBOOT_CONFIG
*   **Feature Coverage:** Mandatory fields, optional fields, NULL pointer handling, backward compatibility
