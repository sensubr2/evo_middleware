MHC_ACM appcatalog L1 Test Summary
====================================

This section summarises the L1 unit tests for the ``engine/MHC_ACM/appstore``
component introduced to cover the PR-delta in EVOLUTION-80 / CR900_CR864.

PR Delta Covered
----------------

The tests exercise the behaviour changes introduced to ``CreatePaitXMLbuffer()``
(static helper called by the public ``AppCatalog_GetDiagnosticsInfo()``):

* ``CLIENT_GetTPListAppInfo()`` is now gated before any transponder-list
  version lookup.
* ``ENGAPIAppBaseConvertAnsiTimeToAnsiTM()`` is called on success to format
  ``last_updated_time`` as ``DDMMYYYY,HHMMSS`` instead of the raw unsigned-long
  value.

.. list-table::
   :widths: 10 55 15 20
   :header-rows: 1

   * - S.No.
     - Test Case ID
     - Result
     - Test Type
   * - 1
     - AppCatalog_GetDiagnosticsInfo_NullBufferTestNegative
     - Pass
     - Negative
   * - 2
     - AppCatalog_GetDiagnosticsInfo_ZeroBufferSizeTestNegative
     - Pass
     - Negative
   * - 3
     - AppCatalog_GetDiagnosticsInfo_GetStoredVersionFailsTestNegative
     - Pass
     - Negative
   * - 4
     - AppCatalog_GetDiagnosticsInfo_TPListAppInfoFailsTestPositive
     - Pass
     - Positive
   * - 5
     - AppCatalog_GetDiagnosticsInfo_StorageGetVersionFailsTestPositive
     - Pass
     - Positive
   * - 6
     - AppCatalog_GetDiagnosticsInfo_FullHappyPathConvertAnsiTimeOKTestPositive
     - Pass
     - Positive
   * - 7
     - AppCatalog_GetDiagnosticsInfo_ConvertAnsiTimeFailsTestPositive
     - Pass
     - Positive (Boundary)

**Total MHC_ACM appcatalog Component Test Cases: 7**

How to Run
----------

.. code-block:: bash

   cd evo_tools/L1Tests/tests/MHC_ACM
   mkdir build && cd build
   cmake ..
   make
   ./Evo_MHC_ACM_Test
