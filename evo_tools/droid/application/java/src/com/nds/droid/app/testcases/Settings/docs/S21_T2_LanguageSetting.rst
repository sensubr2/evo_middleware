S21_T2_LanguageSetting Test Case
===============================

.. _S21_T2_LanguageSetting:

S21_T2_LanguageSetting
======================

.. contents:: Table of Contents
  :local:
  :depth: 2

Overview
--------
S21_T2_LanguageSetting verifies the ability to set and get the display language and preferred audio language using the SystemManager, DisplayControl, and AudioControl interfaces. The test reads the expected values from droid.cfg and ensures the system is reverted to its original state after execution.

Test Steps
----------

* Read display language and preferred audio language from droid.cfg.
* Get the current display and audio language from the system.
* Set the display language and preferred audio language from droid.cfg if they differ from the current values.
* Verify that the values are set correctly.
* Revert the system to the original language settings in unInit().

Validation
----------

* The test passes if both display and audio language are set and verified correctly.
* The test fails if either setting is not verified.

Related Files
-------------

* S21_T2_LanguageSetting.java
* droid.cfg
