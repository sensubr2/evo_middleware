.. _s16_t1_diagnosticscases:

S16_T1_DiagnosticsCases
=======================

Test Scope
----------

This test case verifies the behaviour of Diagnostics APIs for valid scenarios. It covers the following use cases:

*   Retrieving AMS version, driver diagnostics, DU diagnostics, EDID diagnostics, hardware diagnostics, original release number, persistent store diagnostics, SI diagnostics, software diagnostics, software download diagnostics, status diagnostics, and VideoGuard diagnostics.
*   Validates correct handling of supported features and expected values for valid parameters.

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
   *   - **TestCase 1: AMS Version Retrieval**
       -   - Call getAMSVersion().
       - AMS version string is returned or FeatureNotSupportedException is handled.
       - Verifies AMS version retrieval and feature support.
   *   - **TestCase 2: Driver Diagnostics**
       -   - Call getDriverDiagnostics().
           - Retrieve driver version and version string.
       - Valid driver diagnostics object and values are returned.
       - Checks driver diagnostics API for valid output.
   *   - **TestCase 3: DU Diagnostics**
       -   - Call getDUDiagnostics().
       - Valid DU diagnostics object is returned or FeatureNotSupportedException is handled.
       - Verifies DU diagnostics retrieval and feature support.
   *   - **TestCase 4: EDID Diagnostics**
       -   - Call getEDIDDiagnostics().
       - Valid EDID diagnostics object is returned or exception is handled.
       - Checks EDID diagnostics API for valid output or expected exceptions.
   *   - **TestCase 5: Hardware Diagnostics (STB Property)**
       -   - Call getHardwareDiagnostics().
           - Retrieve STB property using valid property parameter.
       - Valid STB property string is returned.
       - Verifies hardware diagnostics and STB property retrieval.
   *   - **TestCase 6: Original Release Number**
       -   - Call getOriginalReleaseNumber().
       - Valid release number is returned or exception is handled.
       - Checks original release number retrieval.
   *   - **TestCase 7: Persistent Store Diagnostics**
       -   - Call getPersistentStoreDiagnostics().
       - Valid persistent store diagnostics object is returned or exception is handled.
       - Verifies persistent store diagnostics retrieval.
   *   - **TestCase 8: SI Diagnostics (Number of TS in Table)**
       -   - Call getSIDiagnostics().
           - Retrieve number of TS in table using valid tableType.
       - Valid number is returned.
       - Checks SI diagnostics for table information.
   *   - **TestCase 9: SI Diagnostics (Table Version)**
       -   - Call getSIDiagnostics().
           - Retrieve table version using valid tableType and event locator.
       - Valid table version is returned.
       - Verifies SI diagnostics for table version retrieval.
   *   - **TestCase 10: Software Diagnostics**
       -   - Call getSoftwareDiagnostics() with valid component.
       - Valid software diagnostics object is returned.
       - Checks software diagnostics API for valid output.
   *   - **TestCase 11: Software Download Diagnostics**
       -   - Call getSoftwareDownloadDiagnostics().
       - Valid object is returned or exception is handled.
       - Verifies software download diagnostics retrieval.
   *   - **TestCase 12: Status Diagnostics (Callback Info)**
       -   - Call getStatusDiagnostics().
           - Retrieve callback info using valid infoType.
       - Valid callback info value is returned.
       - Checks status diagnostics for callback info retrieval.
   *   - **TestCase 13: Status Diagnostics (Tuning Status by TunerId)**
       -   - Call getStatusDiagnostics().
           - Retrieve tuning status using valid tunerId.
       - Valid tuning status value is returned.
       - Verifies tuning status retrieval by tunerId.
   *   - **TestCase 14: Status Diagnostics (Tuning Status by FrontEndType)**
       -   - Call getStatusDiagnostics().
           - Retrieve tuning status using valid frontEndType and tuner.
       - Valid tuning status value is returned or IllegalArgumentException is handled.
       - Checks tuning status retrieval by frontEndType.
   *   - **TestCase 15: VideoGuard Diagnostics**
       -   - Call getVideoGuardDiagnostics().
       - Valid object is returned or exception is handled.
       - Verifies VideoGuard diagnostics retrieval.
   *   - **Uninitialization**
       -   - Release DiagnosticsManager and parameters.
       -
       - Cleans up by releasing resources and parameters after test