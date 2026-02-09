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
<<<<<<< HEAD
| Test Components   | 13                      | Picture, Language, Audio, Banner, Reminder, HDPort, AudioControl, ScreenSaver, ParentalControl, NetworkPreference, IP, IPDiagnostics, EPOnFactoryReset |
=======
| Test Components   | 13                      | Picture, Language, Audio, Banner, Reminder, HDPort, AudioControl, ScreenSaver, ParentalControl, NetworkPreference, IP, IPDiagnostics, FactoryReset |
>>>>>>> fdcbed7d7670562c68a2d8de3cff380f3eef2618
+-------------------+-------------------------+------------------------------------------------------------------+
| Configuration File| droid.cfg               | Contains all settings parameters                                 |
+-------------------+-------------------------+------------------------------------------------------------------+
| API Coverage      | VideoControl, DisplayControl, AudioControl, HDPort, ServiceSelector, IPManager, IPDiagnostics, PersistentStoreManager, TransportStreamManager |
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
<<<<<<< HEAD
| S21_T16_EPOnFactoryReset                      | S21_T16_EPOnFactoryReset.java            | Validates entry point defaults after factory reset operation.  |
=======
| S21_T15_FactoryReset                          | S21_T15_FactoryReset.java                | Validates factory reset functionality and default settings restoration. |
>>>>>>> fdcbed7d7670562c68a2d8de3cff380f3eef2618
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