AutoStandby HandleCAEvents Test Cases Documentation
====================================================

This document provides detailed documentation for the test cases implemented
in ``autostandbyTest.cpp``. It includes descriptions of the test scenarios,
use cases, and the expected results for each test case.

Component Under Test
--------------------

*   **Component:** AppEngine - AutoStandby
*   **Source File:** ``autostandby.c``
*   **Test File:** ``autostandbyTest.cpp``
*   **Function Under Test:** ``AUTOSTANDBY_HandleCAEvents``

Test Suite Overview
-------------------

The test suite for ``AUTOSTANDBY_HandleCAEvents`` verifies the correct
behaviour of the CA-event handler that determines whether the AutoStandby
module needs to be re-initialised after a CA card event.  The key internal
helper ``ReadCEBitValue`` (static) is exercised indirectly through this
public API.

Test areas covered:

*   **CE bit unchanged:** Confirm that ``ENGAPIAutoStandbyInit`` is NOT
    called when the CE bit value read from the card matches the last known
    value.
*   **CE bit changed (0 → 1, residential → commercial):** Confirm that
    ``ENGAPIAutoStandbyInit`` IS called when a different CE bit value is
    detected.
*   **CE bit changed (1 → 0, commercial → residential):** Confirm that
    ``ENGAPIAutoStandbyInit`` IS re-called when CE bit changes back to 0,
    NVRAM settings are restored, and ``PMMSetCEScheduleRebootEnabled(FALSE)``
    is issued.
*   **Card not ready:** Confirm that when ``ENGAPIVideoguardGetCardStatus``
    returns ``ERROR``, the CE bit defaults to 0 (residential mode) and no
    re-init is triggered if the previous value was also 0.

Test Case Details
-----------------

The following table provides a detailed breakdown of the test cases.

.. list-table::
   :widths: 5 45 30 20
   :header-rows: 1

   * - Sr.No.
     - Test Case Name
     - Scenarios Covered
     - Expected Result
   * - 1
     - ``HandleCAEvents_CEBitUnchanged_NoReinitTestNegative``
     - Card ready, CE bit = 0 returned; last known CE bit = 0 (default).
       No change detected.
     - ``ENGAPIAutoStandbyInit`` is NOT called.
   * - 2
     - ``HandleCAEvents_CEBitChanged_ResidentialToCommercial_ReinitsAutoStandbyTestPositive``
     - Card ready, CE bit = 1 (commercial) returned; last known CE bit = 0
       (residential). Change detected.
     - ``ENGAPIAutoStandbyInit`` IS called (verified via
       ``Client_AutoStandRebootConfig``).
   * - 3
     - ``HandleCAEvents_CEBitChanged_CommercialToResidential_ReinitsAutoStandbyTestPositive``
     - f_last_ce_bit_value primed to 1 via first HandleCAEvents call. On the
       second call CE bit returns 0. Change detected (1 → 0).
     - ``ENGAPIAutoStandbyInit`` IS re-called. ``ENGAPIStorageGetAutoStandbyControl``
       restores NVRAM settings. ``PMMSetCEScheduleRebootEnabled(FALSE)`` issued.
   * - 4
     - ``HandleCAEvents_CardNotReady_CEBitDefaultsZero_NoReinitTestNegative``
     - ``ENGAPIVideoguardGetCardStatus`` returns ``ERROR``; CE bit defaults
       to 0. Last known CE bit = 0. No change detected.
     - ``ENGAPIVideoguardReadCaPersonalProperty`` is NOT called.
       ``ENGAPIAutoStandbyInit`` is NOT called.

Total Test Cases: **4**
