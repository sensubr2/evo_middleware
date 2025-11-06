========================================
TC-001: S17_T1_AspectRatio
========================================

Scope
=====

Comprehensive test for setting and verifying preferred AspectRatio and DisplayFormat, including standby/normal mode cycle to ensure persistence of changes.

Test Use Cases
==============

* Set preferred aspect ratio and display format
* Validate current video parameters
* Test parameter persistence through standby mode
* Verify settings after standby/normal mode cycle

Test Steps
==========

1. Initialize with input video channel, aspect ratio, and display format
2. Set preferred aspect ratio and display format
3. Tune to the specified channel
4. Verify current aspect ratio and display format match expected values
5. Cycle STB through standby and normal mode
6. Re-tune to channel and verify parameters persist after cycle

Pass Criteria
=============

.. note::
   * Aspect ratio and display format set successfully
   * Current video parameters match expected values
   * STB successfully cycles through standby/normal mode
   * Settings persist after standby mode cycle
   * All parameter validations pass

Fail Criteria
=============

.. warning::
   * Failed to set aspect ratio or display format
   * Current video parameters do not match expected values
   * Standby mode cycle fails
   * Settings do not persist after standby mode
   * Parameter validation failures


