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
* PAIT application type and ID retrieval through
  ``CLIENT_GetTPListAppInfo``
* PAIT startup entry point index via
  ``CLIENT_DefaultStartupEntryPointIndex`` (ACM and fallback paths)
* PAIT entry point name caching and fallback via
  ``CLIENT_DefaultEntryPointName``
* PAIT fetch-state reset, repeated fetch behavior, cache reuse, and parse-status
  persistence through ``CLIENT_DefaultEntryPointName``
* PAIT default tuning data caching and fallback via
  ``CLIENT_getDefaultTuningData``
* FP monitoring NIT linkage type retrieval via
  ``CLIENT_GetLinkageTypePerFeature`` for LINKAGE_DESC_DATA_FP_MONITOR
  (adaptive test based on CLIENT_FP_MONITOR_NIT_LINKAGE macro,
  NULL-pointer negative, invalid table type negative)

Test Case Details
-----------------

.. list-table::
   :widths: 5 55 25 15
   :header-rows: 1

   * - Sr.No.
     - Test Case Name
     - Scenarios covered
     - Expected Result
   * - 1
     - ``CLIENT_IsTransientSignalLockStatusEnabled_FirstCallSuccessTrue_TestPositive``
     - First call reads config; second call returns cached value.
     - ``TRUE``
   * - 2
     - ``Client_AutoStandRebootConfig_AllFieldsRead_TestPositive``
     - Mandatory and optional AUTO_STANDBY_REBOOT_CONFIG fields read.
     - ``OK``
   * - 3
     - ``Client_AutoStandRebootConfig_OptionalFieldsMissing_TestPositive``
     - Optional fields missing while mandatory fields succeed.
     - ``OK``
   * - 4
     - ``Client_AutoStandRebootConfig_NullPointer_TestNegative``
     - NULL input pointer validation.
     - ``ERROR``
   * - 5
     - ``CLIENT_GetTPListAppInfo_ValidPointer_TestPositive``
     - Valid pointer: returns OK and populates struct (macro defined) or ERROR (not defined).
     - ``OK`` / ``ERROR``
   * - 6
     - ``CLIENT_GetTPListAppInfo_NullPointer_TestNegative``
     - NULL pointer returns ERROR unconditionally.
     - ``ERROR``
   * - 7
     - ``CLIENT_GetHdmiCecConfig_ReturnsConsistentDefaults_positive``
     - Valid pointer returns default HDMI CEC values; repeated calls return identical output.
     - ``OK``
   * - 8
     - ``CLIENT_GetHdmiCecConfig_NullPointerReturnsError_negative``
     - NULL output pointer handling for HDMI CEC config API.
     - ``ERROR``
   * - 9
     - ``CLIENT_DefaultStartupEntryPointIndex_PaitDataAvailable_TestPositive``
     - ACM API returns OK and writes startup index 3; function returns 3.
     - ``3``
   * - 10
     - ``CLIENT_DefaultStartupEntryPointIndex_AcmFails_FallsBackToDefault_TestNegative``
     - ACM API fails; function falls back to CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX.
     - ``CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX``
   * - 11
     - ``CLIENT_DefaultStartupEntryPointIndex_CompileTimeMacroDefined_ReturnsDefaultIndex_TestPositive``
     - ACM fails and CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX is defined; macro value returned.
     - ``CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX``
   * - 12
     - ``CLIENT_DefaultStartupEntryPointIndex_AcmFailsUsesCompiletimeMacro_TestPositive``
     - ACM API fails; compile-time macro value used as final fallback.
     - ``CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX``
   * - 13
     - ``CLIENT_DefaultStartupEntryPointIndex_AcmSucceeds_ReturnsAcmValue_TestPositive``
     - ACM API succeeds returning index 7; function returns that ACM value.
     - ``7``
   * - 14
     - ``CLIENT_DefaultEntryPointName_PaitSuccess_DefaultMode_ReturnsCachedName_TestPositive``
     - SuperLNB inactive; ACM returns names; cache populated; index 0 returns "EP0-Default".
     - ``non-NULL``
   * - 15
     - ``CLIENT_DefaultEntryPointName_CacheAlreadyPopulated_ReturnsCachedName_TestPositive``
     - Cache pre-populated; second call returns cached name without ACM call.
     - ``non-NULL``
   * - 16
     - ``CLIENT_DefaultEntryPointName_AcmStatusError_SkipsAcmCall_TestPositive``
     - f_acm_ep_read_status is ERROR; ACM call skipped; fallback path taken.
     - ``NULL``
   * - 17
     - ``CLIENT_DefaultEntryPointName_FallsBackToCompileTimeArray_TestPositive``
     - ACM fails; config file fails; compile-time DEFAULT array used.
     - ``non-NULL`` (compile-time value)
   * - 18
     - ``CLIENT_DefaultEntryPointName_FallsBackToSuperLnbArray_TestPositive``
     - ACM fails; config file fails; SuperLNB active; SUPERLNB array used.
     - ``non-NULL`` (compile-time value)
   * - 19
     - ``CLIENT_DefaultEntryPointName_PaitFailsClientCfgSucceeds_TestPositive``
     - ACM fails; FEATURE_OPEN_APP_SUPPORT config lookup succeeds.
     - ``non-NULL`` / ``NULL``
   * - 20
     - ``CLIENT_getDefaultTuningData_PaitSuccess_DefaultMode_ReturnsTuningData_TestPositive``
     - SuperLNB inactive; ACM returns tuning data; cache populated; valid data returned.
     - ``OK``
   * - 21
     - ``CLIENT_getDefaultTuningData_CacheAlreadyPopulated_ReturnsCachedData_TestPositive``
     - Cache pre-populated; second call returns cached tuning data without ACM call.
     - ``OK``
   * - 22
     - ``CLIENT_getDefaultTuningData_AcmFails_SuperLNBActive_ReturnsCompiletimeData_TestPositive``
     - ACM fails; SuperLNB active; CLIENT_SUPERLNB_SATELLITE_TUNING_DATA used.
     - ``OK`` / ``ERROR``
   * - 23
     - ``CLIENT_getDefaultTuningData_AcmFails_SuperLNBNotActive_ReturnsCompiletimeData_TestPositive``
     - ACM fails; SuperLNB not active; CLIENT_DEFAULT_SATELLITE_TUNING_DATA used.
     - ``OK`` / ``ERROR``
   * - 24
     - ``CLIENT_getDefaultTuningData_OutOfBoundsIndex_ReturnsError_TestNegative``
     - Index equals EPGE_NV_MAX_ENTRY_POINTS (out of range); all paths return ERROR.
     - ``ERROR``
   * - 25
     - ``CLIENT_getDefaultTuningData_AcmStatusError_SkipsAcmCall_TestPositive``
     - f_acm_tuning_read_status is ERROR; ACM call skipped; fallback taken.
     - ``ERROR``
   * - 26
     - ``DISABLED_CLIENT_getDefaultTuningData_NullPointer_ReturnsError_TestNegative``
     - Disabled: NULL delivery_desc validation (pending NULL-check ordering fix).
     - ``ERROR`` (disabled)
   * - 27
     - ``CLIENT_GetLinkageTypePerFeature_FPMonitor_ValidParams_TestPositive``
     - Adaptive test: When CLIENT_FP_MONITOR_NIT_LINKAGE macro is defined, expects OK and validates linkage_type value; when macro is NOT defined, expects ERROR.
     - ``OK`` (macro defined) or ``ERROR`` (macro not defined)
   * - 28
     - ``CLIENT_GetLinkageTypePerFeature_FPMonitor_NullPointer_TestNegative``
     - NULL linkage_type pointer; function returns ERROR unconditionally.
     - ``ERROR``
   * - 29
     - ``CLIENT_GetLinkageTypePerFeature_FPMonitor_InvalidTableType_BAT_TestNegative``
     - TABLE_TYPE_BAT used instead of TABLE_TYPE_NIT for FP_MONITOR case.
     - ``NOT_OK``
   * - 30
     - ``CLIENT_GetLinkageTypePerFeature_FPMonitor_InvalidTableType_Unknown_TestNegative``
     - Invalid table_type value (99) provided for FP_MONITOR case.
     - ``NOT_OK``
   * - 31
     - ``CLIENT_DefaultEntryPointName_AfterResetRefetchesData_TestPositive``
     - Resetting PAIT fetch state allows a new ACM fetch.
     - Non-NULL
   * - 32
     - ``CLIENT_DefaultEntryPointName_ResetIdempotent_NoSideEffects_TestPositive``
     - Repeated state resets remain safe and permit a later fetch.
     - Non-NULL
   * - 33
     - ``CLIENT_DefaultEntryPointName_AcmEpCountMismatch_NvramUpdated_TestNegative``
     - ACM entry-point count mismatch still persists the parse status to NVRAM.
     - NVRAM updated
   * - 34
     - ``CLIENT_DefaultEntryPointName_NvramGetFails_PutNotCalled_TestNegative``
     - NVRAM read failure prevents writing updated PAIT parse status.
     - No NVRAM write
   * - 35
     - ``CLIENT_DefaultEntryPointName_BackToBackAfterAcmError_SecondSkipsAcm_TestNegative``
     - Repeated calls after ACM failure do not repeat the ACM fetch.
     - One ACM fetch
   * - 36
     - ``CLIENT_DefaultEntryPointName_MultipleBackToBackCalls_AllUseCache_TestPositive``
     - Multiple valid indices return names from the populated cache.
     - Cached names
   * - 37
     - ``CLIENT_DefaultEntryPointName_BackToBackVariousIndices_AllFromCache_TestPositive``
     - Varied valid indices are served from the cache.
     - Cached names
   * - 38
     - ``CLIENT_DefaultEntryPointName_BackToBackNvramUpdatedOnlyOnce_TestPositive``
     - Repeated cached calls update the NVRAM parse status only once.
     - One NVRAM update
   * - 39
     - ``CLIENT_DefaultEntryPointName_BackToBackBoundaryIndices_BothFromCache_TestPositive``
     - First and last valid entry-point indices are served from cache.
     - Cached names
   * - 40
     - ``CLIENT_DefaultEntryPointName_BackToBackSuperLnbCheckOnlyOnce_TestPositive``
     - SuperLNB mode is checked only during the initial cache-populating call.
     - One mode check

Total: 40 test cases
