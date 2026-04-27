CLIENT_CFG Test Cases Documentation
===================================

This document describes L1 test coverage implemented in
``client_cfgTest.cpp`` for ``client_cfg.c``.

Component Under Test
--------------------

* **Component:** CLIENT_CFG (core_4_0/mw_cfg)
* **Source File:** ``client_cfg.c``
* **Test File:** ``client_cfgTest.cpp``

Test Suite Overview
-------------------

This test suite validates:

* transient signal lock status config loading and cache behavior
* auto-standby reboot configuration parsing (mandatory/optional fields)
* HDMI CEC default configuration retrieval through
  ``CLIENT_GetHdmiCecConfig``

Test Case Details
-----------------

.. list-table::
   :widths: 5 35 40 20
   :header-rows: 1

   * - Sr.No.
     - Test Case/Test Suite Name
     - Scenarios covered
     - Expected Result
   * - 1
     - ``positive_CLIENT_IsTransientSignalLockStatusEnabled_FirstCallSuccessTrue``
     - First call reads config; second call returns cached value.
     - ``TRUE``
   * - 2
     - ``positive_Client_AutoStandRebootConfig_AllFieldsRead``
     - Mandatory and optional AUTO_STANDBY_REBOOT_CONFIG fields read.
     - ``OK``
   * - 3
     - ``positive_Client_AutoStandRebootConfig_OptionalFieldsMissing``
     - Optional fields missing while mandatory fields succeed.
     - ``OK``
   * - 4
     - ``negative_Client_AutoStandRebootConfig_NullPointer``
     - NULL input pointer validation.
     - ``ERROR``
   * - 5
     - ``CLIENT_GetHdmiCecConfig_ReturnsConsistentDefaults_positive``
     - Valid pointer returns default HDMI CEC values; repeated calls return identical output.
     - ``OK``
   * - 6
     - ``CLIENT_GetHdmiCecConfig_NullPointerReturnsError_negative``
     - NULL output pointer handling for HDMI CEC config API.
     - ``ERROR``
