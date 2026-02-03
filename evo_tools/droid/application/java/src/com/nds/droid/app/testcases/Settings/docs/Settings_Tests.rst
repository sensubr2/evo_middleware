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
| Test Components   | 12                      | Picture, Language, Audio, Banner, Reminder, HDPort, AudioControl, ScreenSaver, ParentalControl, NetworkPreference, IP, IPDiagnostics |
+-------------------+-------------------------+------------------------------------------------------------------+
| Configuration File| droid.cfg               | Contains all settings parameters                                 |
+-------------------+-------------------------+------------------------------------------------------------------+
| API Coverage      | VideoControl, DisplayControl, AudioControl, HDPort, ServiceSelector, IPManager, IPDiagnostics |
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

**Scope**

Validates IP diagnostics functionality using IPDiagnostics APIs for retrieving comprehensive network information including default gateway, connection status, network interface details, MAC address, DHCP server, DNS servers, and multicast addresses.

**Test Use Cases**

* Get default gateway address
* Get IP connection status (UNKNOWN, ACQUIRING, SUCCESS, FAILED)
* Get network interface information (WiFi SSID, security type, signal strength)
* Get MAC address
* Get DHCP server (with static/dynamic IP detection)
* Get DNS server list
* Get multicast address list (SI Multicast & EMM Multicast GRP)

**Test Steps**

1. Initialize IPManager and retrieve IPDiagnostics instance
2. Test getDefaultGateway() API - retrieve and validate default gateway address
3. Test getIPConnectionStatus() API - retrieve and validate connection status
4. Test getNetworkInterfaceInfo() API - retrieve WiFi network name, security type, and signal strength
5. Test getMACAddress() API - retrieve and validate MAC address
6. Test getDHCPServer() API:
   
   * Check if connection is using static or dynamic IP
   * For static IP: Skip DHCP validation (test passes - DHCP not applicable)
   * For dynamic IP: Validate DHCP server address (must be non-null)

7. Test getDNSServer() API - retrieve and validate DNS server list
8. Test getMulticastAddressList() API - retrieve SI Multicast and EMM Multicast group addresses
9. Validate all API responses and handle exceptions appropriately
10. Clean up resources in unInit()

**Pass Criteria**

* IPManager and IPDiagnostics retrieved successfully
* Default gateway address retrieved (null or valid address)
* IP connection status retrieved successfully
* Network interface information retrieved successfully
* MAC address retrieved and formatted correctly
* DHCP server validation:
  
  * For static IP: Test passes without DHCP validation
  * For dynamic IP: DHCP server address must be valid and non-null

* DNS server list retrieved successfully (null or valid list)
* Multicast address list retrieved successfully (null or valid list)
* All exceptions handled appropriately
* Resources cleaned up properly

**Fail Criteria**

* IPManager or IPDiagnostics initialization fails
* API calls throw unexpected exceptions
* DHCP validation fails for dynamic IP connections (null DHCP server)
* Invalid MAC address format
* Resources not released properly
* Critical exceptions during test execution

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