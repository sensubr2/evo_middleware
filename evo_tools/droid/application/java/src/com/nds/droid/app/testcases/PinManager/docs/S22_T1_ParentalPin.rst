.. _s22-t1-parental-pin-test-details:

S22_T1_ParentalPin Test Case Details
====================================

This document provides a comprehensive overview of the ``S22_T1_ParentalPin`` test case, including its scope, test steps, and detailed descriptions.

Test Case: S22_T1_ParentalPin
------------------------------

Test Scope
----------

.. list-table::
   :widths: 25 75
   :header-rows: 1

   * - Attribute
     - Description
   * - Test Objectives
     - * To test parental PIN change operations via EPG.
       * Validate verification of current PIN.
       * Validate changing PIN to a new value.
       * Validate that the new PIN works correctly.
       * Validate that the old PIN is rejected after change.
       * Validate reverting PIN back to original value.
   * - Service Types Covered
     - * PIN Manager operations
       * Parental Control PIN (Type 0) or CARD PIN (Type 1) depending on configuration
   * - Dependencies
     - * ``PinManager``
       * ``DroidConfig``
       * ``TestCase``
       * ``TestCaseParam``
   * - Assumptions
     - * The system supports PIN management functionality.
       * PIN type is correctly configured in droid.cfg under [PARENTAL_PIN_TEST] section.
       * Current PIN is set correctly in the system.
       * The system allows PIN changes and verification operations.
   * - Pass/Fail Criteria
     - * **Pass:** All 5 steps complete successfully:
         
         1. Current PIN verification succeeds
         2. PIN change to new value succeeds
         3. New PIN verification succeeds
         4. Old PIN is correctly rejected
         5. PIN revert to original value succeeds and is verified
       * **Fail:** Any step fails, an exception is caught during execution, or PIN state cannot be properly restored.

Test Steps and Descriptions
---------------------------

.. list-table::
   :widths: 23 77
   :header-rows: 1

   * - Test Step
     - Description
   * - Initialization
     - 1. Get the ``PinManager`` instance.
       2. Load configuration from droid.cfg file under [PARENTAL_PIN_TEST] section.
       3. Read PIN_TYPE, CURRENT_PIN (4 digits), and NEW_PIN (4 digits) from configuration.
       4. Validate that all required configuration values are present and valid.
   * - Step 1: Verify Current PIN
     - 1. Call ``PinManager.verify()`` with current PIN bytes and PIN type.
       2. Use enableLock=true to decrement remaining tries on failure.
       3. Verify that the current PIN is accepted by the system.
       4. Log success or failure of the verification.
   * - Step 2: Change PIN to New Value
     - 1. Call ``PinManager.change()`` with new PIN bytes and PIN type.
       2. Execute the PIN change command.
       3. Log the result of the change operation.
   * - Step 3: Verify New PIN
     - 1. Call ``PinManager.verify()`` with new PIN bytes and PIN type.
       2. Use enableLock=true to decrement remaining tries on failure.
       3. Verify that the new PIN is accepted by the system.
       4. Log success or failure of the verification.
   * - Step 4: Verify Old PIN Fails
     - 1. Call ``PinManager.verify()`` with old (current) PIN bytes and PIN type.
       2. Use enableLock=false to avoid decrementing tries on expected failure.
       3. Verify that the old PIN is rejected (expected to return false).
       4. Log success (old PIN rejected as expected) or failure (old PIN still works).
   * - Step 5: Revert PIN to Original Value
     - 1. Call ``PinManager.change()`` with original (current) PIN bytes and PIN type.
       2. Execute the PIN revert command.
       3. Call ``PinManager.verify()`` to confirm the revert worked.
       4. Log success or failure of the revert operation.
   * - Cleanup and Error Handling
     - 1. In the finally block, check if PIN was changed (step2Passed) but not reverted (step5Passed).
       2. If PIN needs cleanup, attempt to revert it to original value.
       3. Log any errors during cleanup.
       4. Ensure test result is set appropriately (PASS or FAIL).
   * - Uninitialization
     - 1. Log summary of all 5 steps with their pass/fail status.
       2. Clean up objects by setting PinManager and configuration to null.
       3. Log cleanup completion.

Test Parameters
---------------

.. list-table::
   :widths: 30 70
   :header-rows: 1

   * - Parameter Name
     - Description
   * - ``PIN_TYPE``
     - The type of PIN to test. Configured in droid.cfg under [PARENTAL_PIN_TEST].
       
       - 0 = Parental Control PIN
       - 1 = CARD PIN
   * - ``CURRENT_PIN``
     - The current 4-digit PIN set in the system (e.g., "0000").
       Must be exactly 4 digits as a string.
   * - ``NEW_PIN``
     - The new 4-digit PIN to test PIN change operation (e.g., "1234").
       Must be exactly 4 digits as a string.

PIN Manager Operations
----------------------

.. list-table::
   :widths: 30 70
   :header-rows: 1

   * - Operation
     - Description
   * - ``PinManager.getInstance()``
     - Gets the singleton instance of PinManager for PIN operations.
   * - ``PinManager.verify(byte[] pin, int pinType, boolean enableLock)``
     - Verifies if the provided PIN is correct.
       
       - Returns true if PIN matches, false otherwise.
       - enableLock=true decrements remaining tries on failure.
       - enableLock=false does not decrement tries (for negative tests).
   * - ``PinManager.change(byte[] newPin, int pinType)``
     - Changes the PIN to a new value.
       
       - newPin must be exactly 4 bytes.
       - pinType determines which PIN category to change.

Error Handling
--------------

The test case implements comprehensive error handling:

* **PinException Handling:** All PIN operations are wrapped in try-catch blocks to handle PinException with appropriate error message logging.
* **General Exception Handling:** Catches and logs all general exceptions with stack traces for debugging.
* **Configuration Validation:** Validates that all required configuration values are present and in correct format (4 digits for PINs).
* **Cleanup Guarantee:** Uses finally block to ensure PIN is reverted if test fails after changing it, preventing device state corruption.
* **State Tracking:** Tracks completion of each step (step1Passed through step5Passed) to enable proper cleanup and reporting.
* **Graceful Failure:** Failed steps are logged with detailed error messages, and test execution stops at first failure while attempting cleanup.

Configuration Example
--------------------

Example droid.cfg configuration for this test::

    [PARENTAL_PIN_TEST]
    # PIN type (0 = Parental Control PIN, 1 = CARD PIN)
    PIN_TYPE = 1
    
    # Current PIN (4-digit string, e.g., "0000")
    CURRENT_PIN = "0000"
    
    # New PIN for testing (4-digit string, e.g., "1234")
    NEW_PIN = "1234"
