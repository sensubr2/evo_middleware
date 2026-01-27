========================================
Settings Test Cases
========================================

.. contents:: Table of Contents
   :depth: 3
   :local:

1. Overview
===========

This document describes the Evo Platform L3 Settings module test cases with structured details for scope, use cases, steps, and criteria. It covers Picture Settings, Language Setting, Preferred Audio Language, Banner Settings, Reminder PopUp Settings, HDPort Settings, and Audio Control Settings.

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
| Test Components   | 11                      | Picture, Language, Audio, Banner, Reminder, HDPort, AudioControl, ScreenSaver, ParentalControl, NetworkPreference, IP |
+-------------------+-------------------------+------------------------------------------------------------------+
| Configuration File| droid.cfg               | Contains all settings parameters                                 |
+-------------------+-------------------------+------------------------------------------------------------------+
| API Coverage      | VideoControl, DisplayControl, AudioControl, HDPort, ServiceSelector |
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