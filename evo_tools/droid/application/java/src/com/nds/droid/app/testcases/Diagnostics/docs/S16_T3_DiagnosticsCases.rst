.. _s16_t3_diagnosticscases:

S16_T3_DiagnosticsCases
=======================

Test Scope
----------

This test case verifies the behaviour of
``DiagnosticsManager.getFeatureDiagnosticInfo(FEATURE_ID_APPSTORE_INFO)``
on HW targets. It validates that the returned diagnostic string contains
the expected App Store EPG transponder list fields.

This test is enabled for HW targets only and is excluded from vSTB targets.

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
       -   - Obtain ``DiagnosticsManager`` instance.
       -
       - Ensures a clean test environment by setting up the diagnostics
         manager.
   *   - **TestCase 1: AppStore Diagnostic Info**
       -   - Call
             ``getFeatureDiagnosticInfo(FEATURE_ID_APPSTORE_INFO)``.
           - Inspect the returned string.
       - Primary: string contains ``EPG Transponder List``, ``Ver:-``,
         ``Last_updated_Time:-``, and ``Status:-``. Fallback: string
         contains ``EPG Transponder List   Ver:- Not Available``.
       - Verifies that the App Store diagnostic info string satisfies at
         least one of the two accepted formats. The test fails only when
         neither condition is met.
   *   - **Uninitialization**
       -   - Release ``DiagnosticsManager`` reference.
       -
       - Cleans up resources after test completion.
