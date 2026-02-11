========================================
Settings Test Cases
========================================

.. contents:: Table of Contents
   :depth: 3
   :local:

1. Overview
===========

This document describes the Evo Platform L3 Settings module test cases with structured details for scope, use cases, steps, and criteria. It covers Picture Settings, Language Setting, Preferred Audio Language, Banner Settings, Reminder PopUp Settings, HDPort Settings, Audio Control Settings, and Entry Point Factory Reset validation.

2. Test Suite Details
======================

Test Suite Overview
--------------------

Comprehensive test suite for Settings functionality covering all configuration and validation scenarios for Evo Platform L3 Settings APIs including audio control and Audio Control settings management.

Suite Configuration
--------------------

+-------------------+-------------------------+------------------------------------------------------------------+
| Parameter         | Value                   | Description                                                      |
+===================+=========================+==================================================================+
| Suite Title       | SettingsSuite           |                                                                  |
+-------------------+-------------------------+------------------------------------------------------------------+
| Suite Number      | 21                      |                                                                  |
+-------------------+-------------------------+------------------------------------------------------------------+
| Test Components   | 17                      | Picture, Language, Audio, Banner, Reminder, HDPort, AudioControl, ScreenSaver, ParentalControl, NetworkPreference, IP, IPDiagnostics, SetTime, ClearLock, EPOnFactoryReset, PVRSettings, FactoryReset |
+-------------------+-------------------------+------------------------------------------------------------------+
| Configuration File| droid.cfg               | Contains all settings parameters                                 |
+-------------------+-------------------------+------------------------------------------------------------------+
| API Coverage      | VideoControl, DisplayControl, AudioControl, HDPort, ServiceSelector, IPManager, IPDiagnostics, PersistentStoreManager, TimeBasedBlockConfig, TransportStreamManager, PVRControl |
+-------------------+-------------------------+------------------------------------------------------------------+

3. Test Cases Summary
=====================

+-----------------------------------------------+------------------------------------------+---------------------------------------------------------------+
| Test Case Name                                | File Name                                | Description                                                   |
+===============================================+==========================================+===============================================================+
| S21_T1_PictureSettings                        | S21_T1_PictureSettings.java              | Validates aspect ratio and display format settings.           |
+-----------------------------------------------+------------------------------------------+---------------------------------------------------------------+
| S21_T2_LanguageSetting                        | S21_T2_LanguageSetting.java              | Validates display and audio language settings.                |
+-----------------------------------------------+------------------------------------------+---------------------------------------------------------------+
| S21_T3_PreferredAudioLanguageSetting           | S21_T3_PreferredAudioLanguageSetting.java | Validates preferred audio language settings.                  |
+-----------------------------------------------+------------------------------------------+---------------------------------------------------------------+
| S21_T4_BannerSettingsTest                     | S21_T4_BannerSettingsTest.java           | Validates banner time settings.                               |
+-----------------------------------------------+------------------------------------------+---------------------------------------------------------------+
| S21_T5_ReminderPopUpSettingsTest               | S21_T5_ReminderPopUpSettingsTest.java     | Validates auto tune and event reminder settings.              |
+-----------------------------------------------+------------------------------------------+---------------------------------------------------------------+
| S21_T6_HDPortSettingsTest                     | S21_T6_HDPortSettingsTest.java           | Validates HDPort functionality and settings.                  |
+-----------------------------------------------+------------------------------------------+---------------------------------------------------------------+
| S21_T7_AudioControlSettingsTest               | S21_T7_AudioControlSettingsTest.java     | Validates audio control functionality and settings.           |
+-----------------------------------------------+------------------------------------------+---------------------------------------------------------------+
| S21_T8_ScreenSaverSettings                    | S21_T8_ScreenSaverSettings.java          | Validates EPG buffer settings using PersistentStoreManager.   |
+-----------------------------------------------+------------------------------------------+---------------------------------------------------------------+
| S21_T9_ParentalControlSettings                | S21_T9_ParentalControlSettings.java      | Validates parental control settings using VideoGuardControl.  |
+-----------------------------------------------+------------------------------------------+---------------------------------------------------------------+
| S21_T10_NetworkPreferenceSettings             | S21_T10_NetworkPreferenceSettings.java   | Validates network preference settings and connectivity options. |
+-----------------------------------------------+------------------------------------------+---------------------------------------------------------------+
| S21_T11_IP_Settings                           | S21_T11_IP_Settings.java                 | Validates IP configuration settings and network parameters.   |
+-----------------------------------------------+------------------------------------------+---------------------------------------------------------------+
| S21_T12_IPDiagnostics                         | S21_T12_IPDiagnostics.java               | Validates IP diagnostics APIs for network information retrieval. |
+-----------------------------------------------+------------------------------------------+---------------------------------------------------------------+
| S21_T17_PVRSettings                           | S21_T17_PVRSettings.java                 | Validates PVR control settings for RB depth and guard times. |
+-----------------------------------------------+------------------------------------------+---------------------------------------------------------------+
| S21_T15_FactoryReset                          | S21_T15_FactoryReset.java                | Validates factory reset functionality and default settings restoration. |
| S21_T13_SetTimeSettings                       | S21_T13_SetTimeSettings.java             | Validates time-based block settings using TimeBasedBlockConfig APIs. |
+-----------------------------------------------+------------------------------------------+---------------------------------------------------------------+
| S21_T14_ClearLockSettings                     | S21_T14_ClearLockSettings.java           | Validates clear lock settings and block mode configuration.   |
+-----------------------------------------------+------------------------------------------+---------------------------------------------------------------+
| S21_T16_EPOnFactoryReset                      | S21_T16_EPOnFactoryReset.java            | Validates entry point defaults after factory reset operation.  |
+-----------------------------------------------+------------------------------------------+---------------------------------------------------------------+

4. Detailed Test Cases
======================

4.1 S21_T1_PictureSettings
--------------------------
.. include:: S21_T1_PictureSettings.rst

4.2 S21_T2_LanguageSetting
--------------------------
.. include:: S21_T2_LanguageSetting.rst

4.3 S21_T3_PreferredAudioLanguageSetting
----------------------------------------
.. include:: S21_T3_PreferredAudioLanguageSetting.rst

4.4 S21_T4_BannerSettingsTest
-----------------------------
.. include:: S21_T4_BannerSettingsTest.rst

4.5 S21_T5_ReminderPopUpSettingsTest
------------------------------------
.. include:: S21_T5_ReminderPopUpSettingsTest.rst

4.6 S21_T6_HDPortSettingsTest
-----------------------------
.. include:: S21_T6_HDPortSettingsTest.rst

4.7 S21_T7_AudioControlSettingsTest
----------------------------
.. include:: S21_T7_AudioControlSettingsTest.rst

4.8 S21_T8_ScreenSaverSettings
------------------------------
.. include:: S21_T8_ScreenSaverSettings.rst

4.9 S21_T9_ParentalControlSettings
----------------------------------
.. include:: S21_T9_ParentalControlSettings.rst

4.10 S21_T10_NetworkPreferenceSettings
--------------------------------------
.. include:: S21_T10_NetworkPreferenceSettings.rst

4.11 S21_T11_IP_Settings
------------------------
.. include:: S21_T11_IP_Settings.rst

4.12 S21_T12_IPDiagnostics
--------------------------
.. include:: S21_T12_IPDiagnostics.rst

4.13 S21_T15_FactoryReset
-------------------------

**Scope**

Validates factory reset functionality using PersistentStoreManager to restore all NVRAM settings to their default values as defined in client.h CLIENT_* functions. This test ensures factory reset correctly restores default settings for Entry Point, LNB Mode, and Display Language.

**Test Use Cases**

* Perform factory reset using NV_ALL_ITEM parameter
* Validate Entry Point default value (CLIENT_GetEntryPoint)
* Validate LNB Mode default value (CLIENT_GetLnbMode)
* Validate Display Language default value (CLIENT_GetXtvDefaultSystemSettingsData)

**Test Steps**

1. Initialize SystemManager, PersistentStoreManager, and TimerManager
2. Load expected default values from droid.cfg [FACTORY_RESET_DEFAULTS] section
3. Perform factory reset using PersistentStoreManager.resetSettings(NV_ALL_ITEM)
4. Call SystemManager.setupDone(true) to complete reset process
5. Wait for post-reset delay (configurable, default 1000ms)
6. Validate Entry Point against expected default (CLIENT_GetEntryPoint)
7. Validate LNB Mode against expected default (CLIENT_GetLnbMode)
8. Validate Display Language against expected default (CLIENT_GetXtvDefaultSystemSettingsData)
9. Report validation summary with total checks, passed, and failed counts
10. Clean up resources in unInit() - box remains in factory default state

**Pass Criteria**

* SystemManager, PersistentStoreManager, and TimerManager initialized successfully
* Expected default values loaded from droid.cfg configuration
* Factory reset (NV_ALL_ITEM) completed without exceptions
* Entry Point matches expected default value from CLIENT_GetEntryPoint
* LNB Mode matches expected default value from CLIENT_GetLnbMode
* Display Language matches expected default value from CLIENT_GetXtvDefaultSystemSettingsData
* All three validation checks pass successfully
* Resources cleaned up properly

**Fail Criteria**

* Manager initialization fails (SystemManager, PersistentStoreManager, or TimerManager)
* Configuration loading fails or required default values are missing
* Factory reset operation throws PersistentStoreException
* Entry Point does not match expected default value
* LNB Mode does not match expected default value
* Display Language does not match expected default value
* Any validation check fails
* Critical exceptions during test execution

4.13 S21_T16_EPOnFactoryReset
-----------------------------
.. include:: S21_T16_EPOnFactoryReset.rst
4.13 S21_T17_PVRSettings
------------------------

**Scope**

Validates PVR (Personal Video Recorder) control settings including Review Buffer (RB) depth, Start Guard Time (SGT), and End Guard Time (EGT) using PVRControl APIs. Ensures that PVR settings can be properly configured, persisted, and retrieved from the system.

**Test Use Cases**

* Get and validate default PVR control settings (guard times and RB duration)
* Set and validate Start Guard Time (SGT) with multiple test values
* Set and validate End Guard Time (EGT) with multiple test values
* Set and validate Review Buffer (RB) duration with multiple test values
* Verify settings persistence across system commits
* Restore original PVR settings after testing

**Test Steps**

1. Initialize SystemManager and retrieve PVRControl instance
2. Read PVR settings configuration from droid.cfg (guard time test values, RB duration test values, and default expected values)
3. Step 1: Get current PVR settings and validate against expected defaults from configuration:
   
   * Get Start Guard Time using getRecordGuardTime(GUARD_TIME_TYPE_START)
   * Get End Guard Time using getRecordGuardTime(GUARD_TIME_TYPE_END)
   * Get RB Duration using getRBDuration()
   * Validate each value matches expected defaults from droid.cfg (fail immediately on mismatch)
   * Store original values for restoration

4. Step 2: Test setting and validating guard times in loop:
   
   * For each guard time test value from configuration:
   * Set Start Guard Time using setRecordGuardTime(value, GUARD_TIME_TYPE_START)
   * Set End Guard Time using setRecordGuardTime(value, GUARD_TIME_TYPE_END)
   * Commit changes to persistent store using setXTVControl()
   * Re-read PVRControl to verify persistence
   * Validate both guard times match the set values (fail fast on mismatch)

5. Step 3: Test setting and validating RB duration in loop:
   
   * For each RB duration test value from configuration:
   * Set RB Duration using setRBDuration(value, true)
   * Commit changes to persistent store using setXTVControl()
   * Re-read PVRControl to verify persistence
   * Validate RB duration matches the set value (fail fast on mismatch)

6. Step 4: Restore original values:
   
   * Restore Start Guard Time to original value
   * Restore End Guard Time to original value
   * Restore RB Duration to original value
   * Commit changes to persist restoration

7. Handle all PersistentStoreException and InvalidParameterException appropriately
8. Clean up resources in unInit()

**Pass Criteria**

* SystemManager and PVRControl retrieved successfully
* Configuration parameters loaded from droid.cfg successfully
* Default PVR values match expected values from configuration
* All Start Guard Time test values set, committed, and validated successfully
* All End Guard Time test values set, committed, and validated successfully
* All RB Duration test values set, committed, and validated successfully
* Settings persist correctly after each commit operation
* Original PVR settings restored successfully after all tests
* All exceptions handled appropriately
4.13 S21_T13_SetTimeSettings
----------------------------

**Scope**

Validates time-based block settings using TimeBasedBlockConfig APIs for configuring start time, end time, recurrence mode, and repeat days for time-based content blocking functionality.

**Test Use Cases**

* Get and validate default time-based block settings
* Set and verify start time (seconds from midnight)
* Set and verify end time (seconds from midnight)
* Set and verify recurrence mode (REPEAT or ONCE)
* Set and verify repeat days (bitmask for days of week)
* Persist settings using SystemManager
* Restore original settings after test

**Test Steps**

1. Initialize VideoGuardControl and retrieve TimeBasedBlockConfig instance
2. Read test configuration parameters from droid.cfg:
   
   * SET_TIME_START_TIME (seconds from midnight)
   * SET_TIME_END_TIME (seconds from midnight)
   * SET_TIME_RECURRENCE_MODE (0=REPEAT, 1=ONCE)
   * SET_TIME_REPEAT_DAYS (bitmask: SUN=0x01, MON=0x02, TUE=0x04, WED=0x08, THU=0x10, FRI=0x20, SAT=0x40)

3. Get and store original time settings (start time, end time, recurrence mode, repeat days)
4. Validate default values in Set Time screen
5. Set start time using setStartTime() API and validate
6. Set end time using setEndTime() API and validate
7. Set recurrence mode using setRecurrenceMode() API and validate
8. Set repeat days using setRepeatDays() API and validate
9. Persist all settings using SystemManager.setVideoGuardControl()
10. Verify all settings from same TimeBasedBlockConfig instance
11. Restore original time settings
12. Clean up resources in unInit()

**Pass Criteria**

* VideoGuardControl and TimeBasedBlockConfig retrieved successfully
* All test configuration parameters loaded from droid.cfg
* Original time settings retrieved and stored successfully
* All time settings (start time, end time, recurrence mode, repeat days) set and validated successfully
* Settings persisted correctly via SystemManager
* Original settings restored successfully after test
* No exceptions or errors during test execution
* Resources cleaned up properly

**Fail Criteria**

* VideoGuardControl or TimeBasedBlockConfig initialization fails
* Configuration parameters missing or invalid in droid.cfg
* Any time setting fails to apply or validate
* Settings persistence fails via SystemManager
* Original settings not restored correctly
* API calls throw unexpected exceptions
* Resources not released properly

4.14 S21_T14_ClearLockSettings
------------------------------

**Scope**

Validates clear lock settings functionality using TimeBasedBlockConfig APIs for managing block mode configuration (SERVICE_LOCK vs MASTER_LOCK) and enabled status of time-based content blocking.

**Test Use Cases**

* Get current block mode (SERVICE_LOCK or MASTER_LOCK)
* Get and set enabled status for time-based blocking
* Set and validate block mode changes
* Toggle between SERVICE_LOCK and MASTER_LOCK modes
* Persist settings using SystemManager
* Restore original settings after test

**Test Steps**

1. Initialize VideoGuardControl and retrieve TimeBasedBlockConfig instance
2. Read test configuration from droid.cfg (optional):
   
   * SET_BLOCK_MODE (1=SERVICE_LOCK, 2=MASTER_LOCK)
   * If not configured, use toggle logic based on current mode

3. Get and log current block mode using getBlockMode() API
4. Store original block mode and enabled status
5. Check enabled status using isEnabled() API
6. If not enabled, enable using enable(true) API and validate
7. Persist enabled status via SystemManager.setVideoGuardControl()
8. Set new block mode using setBlockMode() API
9. Persist block mode changes via SystemManager
10. Verify block mode from same TimeBasedBlockConfig instance
11. Restore original block mode and enabled status
12. Verify restoration of original settings
13. Clean up resources in unInit()

**Pass Criteria**

* VideoGuardControl and TimeBasedBlockConfig retrieved successfully
* Current block mode retrieved successfully
* Enabled status checked and set correctly (if needed)
* Block mode set and validated successfully
* All settings persisted correctly via SystemManager
* Original settings restored and verified successfully
* Block mode values are valid (1=SERVICE_LOCK or 2=MASTER_LOCK)
* No exceptions or errors during test execution
* Resources cleaned up properly

**Fail Criteria**

* SystemManager or PVRControl initialization fails
* Configuration parameters missing from droid.cfg
* Default PVR values do not match expected values from configuration
* Any guard time or RB duration set operation fails
* Values do not persist correctly after commit
* Read-back values do not match set values
* PersistentStoreException or InvalidParameterException occurs
* Original settings restoration fails
* Critical exceptions during test execution
* VideoGuardControl or TimeBasedBlockConfig initialization fails
* Invalid block mode value from configuration (must be 1 or 2)
* Block mode setting fails to apply or validate
* Enabled status setting fails to apply or validate
* Settings persistence fails via SystemManager
* Original settings not restored correctly
* Block mode mismatch after setting
* API calls throw unexpected exceptions
* Resources not released properly

5. Pass Criteria
================

.. note::
   * All settings are applied and validated successfully for each test case.
   * System state is reverted to original values after each test.
   * No exceptions or errors during configuration, setting, or validation.

6. Fail Criteria
================

.. warning::
   * Any setting fails to apply or validate.
   * Exceptions or errors occur during test execution.
   * System state is not reverted correctly after test.
