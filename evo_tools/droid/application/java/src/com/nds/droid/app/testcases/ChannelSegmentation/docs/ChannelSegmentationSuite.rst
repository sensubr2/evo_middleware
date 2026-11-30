======================================
Channel Segmentation Test Suite
======================================

.. contents:: Table of Contents
   :depth: 3
   :local:

1. Overview
===========

This document describes the Channel Segmentation L3 test suite. It validates channel segmentation profile diagnostics, switched-service information exposed by the service list, and currently applicable promo text.

2. Test Suite Details
=====================

Test Suite Overview
-------------------

The suite initializer does not tune a service. T1 reads channel segmentation profile data through diagnostics. T2 scans the available DVB services for switched-service information. T3 reads the currently applicable campaign promo text and validates its language code.

Key functionality tested:

* Availability and validity of channel segmentation profile and campaign data
* Applicable profile identifiers are in the unsigned-byte range
* Switched-service locators are available for an original and switched service
* Optional switched-service audio language is read when available
* Applicable promo text is non-empty and has a non-null three-character language code

Suite Configuration
-------------------

.. list-table::
   :header-rows: 1
   :widths: 20 35 45

   * - Parameter
     - Value
     - Description
   * - Suite Title
     - ChannelSegmentation
     - Channel Segmentation test suite
   * - Suite Number
     - S28
     - Channel Segmentation test suite identifier
   * - Test Components
     - 3 test cases
     - Profile diagnostics, switched-service information, and promo text
   * - Feature
     - ``FEATURE_CHANNEL_SEGMENTATION_ON``
     - Suite is built and linked when Channel Segmentation is enabled
   * - Diagnostics
     - Channel Segmentation diagnostics
     - Provides profile, campaign, and applicable-profile data
   * - Service Information
     - DVB service list
     - Provides switched-service information for available services
   * - Promo Text
     - Campaign promo text information
     - Provides the currently applicable promo text and its language code

3. Test Cases Summary
=====================

+-----------------------------------------+--------------------------------------+------------------------------------------------------+
| Test Case Name                          | File Name                            | Description                                          |
+=========================================+======================================+======================================================+
| TC-001: S28_T1_ProfileData              | S28_T1_ProfileData.java              | Validates profile and campaign diagnostics           |
+-----------------------------------------+--------------------------------------+------------------------------------------------------+
| TC-002: S28_T2_SwitchedServiceInfo      | S28_T2_SwitchedServiceInfo.java      | Validates switched-service information               |
+-----------------------------------------+--------------------------------------+------------------------------------------------------+
| TC-003: S28_T3_PromoTextInfo            | S28_T3_PromoTextInfo.java            | Validates applicable promo text and language code    |
+-----------------------------------------+--------------------------------------+------------------------------------------------------+

4. Detailed Test Cases
======================

4.1 TC-001: S28_T1_ProfileData
------------------------------

Scope
~~~~~

Reads channel segmentation diagnostics and validates that the profile and campaign filenames are present, their versions fit in an unsigned 16-bit value, and applicable profile identifiers fit in an unsigned byte.

Test Steps
~~~~~~~~~~

1. Obtain the channel segmentation diagnostics from ``DiagnosticsManager``.
2. Read the profile filename and version, campaign filename and version, and applicable profiles.
3. Verify that both filenames are non-null, both versions are in the range 0–65535, and the applicable-profile array is non-null with each entry in the range 0–255.
4. Pass if all validations succeed; otherwise fail.

Pass Criteria
~~~~~~~~~~~~~

* Channel segmentation diagnostics are available.
* The profile and campaign filenames are non-null.
* The profile and campaign versions are in the unsigned 16-bit range.
* The applicable-profile array is available and all entries are in the unsigned-byte range.

Fail Criteria
~~~~~~~~~~~~~

* Diagnostics are unavailable or an exception occurs.
* Either filename is null, either version is outside the unsigned 16-bit range, or the applicable-profile array is null or contains an out-of-range value.

4.2 TC-002: S28_T2_SwitchedServiceInfo
---------------------------------------

Scope
~~~~~

Scans the available DVB services and passes when at least one service has switched-service information with non-null locators for both the original and switched services. Audio language is optional and is logged when available.

Test Steps
~~~~~~~~~~

1. Create a DVB service filter for all service types.
2. Obtain the service list and scan each available service.
3. Read switched-service information for each non-null service.
4. When switched-service information and its locator are available, verify that both the original and switched service locators are non-null.
5. Log the switched service identifiers and optional audio language when available.
6. Pass if at least one service has both locators; otherwise fail.

Pass Criteria
~~~~~~~~~~~~~

* The service list contains at least one service with switched-service information and non-null original and switched service locators.

Fail Criteria
~~~~~~~~~~~~~

* The service list is unavailable, no qualifying switched service is found, or an exception occurs while filtering or scanning services.

4.3 TC-003: S28_T3_PromoTextInfo
--------------------------------

Scope
~~~~~

Reads the currently applicable campaign promo text through ``SIManager`` and validates that the text is non-empty and its language code is non-null and exactly three characters.

Test Steps
~~~~~~~~~~

1. Obtain the applicable promo text information from ``SIManager``.
2. Read the promo text and its language code.
3. Pass if the promo text is non-empty and the language code contains exactly three characters; otherwise fail.

Pass Criteria
~~~~~~~~~~~~~

* Applicable promo text is available and non-empty.
* The promo text language code is non-null and exactly three characters.

Fail Criteria
~~~~~~~~~~~~~

* Promo text information is unavailable, the text is null or empty, or the language code is null or not three characters.
* An exception occurs while retrieving promo text information.

5. Dependencies and Requirements
================================

* The build must enable ``FEATURE_CHANNEL_SEGMENTATION_ON`` for the Channel Segmentation test classes and run link to be included.
* The platform must provide channel segmentation diagnostics through ``DiagnosticsManager``.
* The SI service list and switched-service information must be available.
* At least one available service must provide switched-service information for T2 to pass.
* The SI promo text information and an applicable campaign promo text must be available for T3 to pass.

6. Test Execution Flow
======================

.. code-block:: text

   Initialize suite
      ↓
   T1: Read and validate Channel Segmentation diagnostics
      ↓
   Report T1 result
      ↓
   T2: Scan services for switched-service information
      ↓
   Report T2 result
      ↓
   T3: Read applicable campaign promo text
      ↓
   Validate non-empty text and three-character language code
      ↓
   Report T3 result

7. Usage Notes
==============

* The suite and its run link are included only when ``FEATURE_CHANNEL_SEGMENTATION_ON`` is enabled.
* T1 validates the availability and numeric ranges of diagnostics values; it does not require the profile array to contain a particular identifier.
* T2 requires at least one qualifying switched service; audio language is optional.
* T3 validates the presence and three-character length of the returned language code; it does not assert a specific language.
