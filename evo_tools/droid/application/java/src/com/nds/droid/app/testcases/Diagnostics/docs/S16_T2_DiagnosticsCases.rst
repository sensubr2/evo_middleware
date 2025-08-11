.. _s16_t2_diagnosticscases:

S16_T2_DiagnosticsCases
=======================

Test Scope
----------

This test case verifies the behaviour of Diagnostics APIs for invalid scenarios. It covers the following use cases:

*   Attempting to retrieve diagnostics information using invalid parameters for STB property, TableType, software component, callback info type, tunerId, and frontEndType.
*   Validates correct exception handling and error reporting for unsupported or out-of-range values.

Test Steps and Expected Results
-------------------------------

.. list-table::
   :widths: 10 20 20 50
   :header-rows: 1

   *   - Use Case
       - Steps
       - Expected Result
       - Description
   *   - **Initialization**
       -   - Initialize DiagnosticsManager and extract test parameters.
       -
       - Ensures a clean test environment by setting up required objects and parameters.
   *   - **TestCase 1: Invalid STB Property**
       -   - Call getHardwareDiagnostics().
           - Attempt to retrieve STB property using invalid property parameter.
       - InvalidParameterException is thrown.
       - Verifies error handling for invalid STB property values.
   *   - **TestCase 2: Invalid TableType (Number of TS in Table)**
       -   - Call getSIDiagnostics().
           - Attempt to retrieve number of TS in table using invalid tableType.
       - InvalidParameterException is thrown.
       - Checks SI diagnostics for invalid tableType parameter.
   *   - **TestCase 3: Invalid TableType (Table Version)**
       -   - Call getSIDiagnostics().
           - Attempt to retrieve table version using invalid tableType and event locator.
       - InvalidParameterException is thrown.
       - Verifies SI diagnostics for invalid table version retrieval.
   *   - **TestCase 4: Invalid Software Component**
       -   - Call getSoftwareDiagnostics() with invalid component.
       - InvalidParameterException is thrown.
       - Checks software diagnostics API for invalid component handling.
   *   - **TestCase 5: Invalid Callback Info Type**
       -   - Call getStatusDiagnostics().
           - Attempt to retrieve callback info using invalid infoType (-1).
       - InvalidParameterException is thrown.
       - Checks status diagnostics for invalid callback info type.
   *   - **TestCase 6: Invalid TunerId**
       -   - Call getStatusDiagnostics().
           - Attempt to retrieve tuning status using invalid tunerId.
       - IllegalArgumentException is thrown.
       - Verifies tuning status retrieval for invalid tunerId.
   *   - **TestCase 7: Invalid FrontEndType**
       -   - Call getStatusDiagnostics().
           - Attempt to retrieve tuning status using invalid frontEndType and tuner.
       - IllegalArgumentException is thrown.
       - Checks tuning status retrieval for invalid frontEndType.
   *   - **Uninitialization**
       -   - Release DiagnosticsManager and parameters.
       -
       - Cleans up by releasing resources and parameters after test completion.