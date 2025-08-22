========================================
BMail Test Cases (Redesigned)
========================================

.. contents:: Table of Contents
   :depth: 3
   :local:

1. Overview
===========

This document describes the BMail module test cases with structured details for scope, use cases, steps, and criteria.

2. Test Suite Details
======================

Test Suite Overview
--------------------

Comprehensive test suite for BMail functionality covering BMail reception, status management, urgency levels, and message filtering capabilities.

Suite Configuration
--------------------

+-------------------+-------------------------+------------------------------------------------------------------+
| Parameter         | Value                   | Description                                                      |
+===================+=========================+==================================================================+
| Suite Title       | BMailSuite              |                                                                  |
+-------------------+-------------------------+------------------------------------------------------------------+
| Suite Number      | 11                      |                                                                  |
+-------------------+-------------------------+------------------------------------------------------------------+
| Test Services     | 2 Services              | service1, service2                                               |
+-------------------+-------------------------+------------------------------------------------------------------+
| BMail Types       | Regular, Urgent         | Support for both regular and urgent BMail messages              |
+-------------------+-------------------------+------------------------------------------------------------------+
| Message States    | Read, Unread            | Status tracking for BMail messages                              |
+-------------------+-------------------------+------------------------------------------------------------------+
| Filter Support    | NO_FILTER_MASK          | BMail filtering capabilities                                     |
+-------------------+-------------------------+------------------------------------------------------------------+
| BMail Messages    | 8 Test Messages         | BMail0 through BMail7 with various configurations               |
+-------------------+-------------------------+------------------------------------------------------------------+
| Deletability      | Deletable, Non-Deletable| Support for both deletable and non-deletable messages          |
+-------------------+-------------------------+------------------------------------------------------------------+

3. Test Cases Summary
=====================

+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| Test Case Name                                                | File Name                                        | Description                                                   |
+===============================================================+==================================================+===============================================================+
| TC-001: S11_T1_BmailTestCase                                  | S11_T1_BmailTestCase.java                        | Verify BMail status and urgency level validation.            |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+

4. Detailed Test Cases
======================

4.1 TC-001: S11_T1_BmailTestCase
---------------------------------

Scope
~~~~~

Verify BMail reception status and urgency level validation for received messages.

Test Use Cases
~~~~~~~~~~~~~~

* Validate new BMail reception status
* Verify BMail urgency levels
* Check BMail read/unread status
* Filter BMail messages

Test Steps
~~~~~~~~~~

1. Create BMail filter with NO_FILTER_MASK
2. Get BMail list from BMail Manager
3. Locate BMail0 (regular, non-deletable)
4. Verify BMail0 is unread
5. Locate BMail1 (regular, deletable)
6. Verify BMail1 is not urgent
7. Validate test results

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * BMail0 status is unread
   * BMail1 status is regular (not urgent)
   * BMail messages found successfully
   * No exceptions during processing

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * BMail0 is marked as read
   * BMail1 is marked as urgent
   * BMail messages not found
   * Exceptions encountered during execution

5. BMail Test Configuration
===========================

BMail Message Types
-------------------

+------------+------------------+------------------+----------------------+
| BMail ID   | Title            | Type             | Properties           |
+============+==================+==================+======================+
| BMail0     | Mail0            | Regular          | Non-Deletable        |
+------------+------------------+------------------+----------------------+
| BMail1     | Mail1            | Regular          | Deletable            |
+------------+------------------+------------------+----------------------+
| BMail2     | (Empty)          | Regular          | Deletable, No Title  |
+------------+------------------+------------------+----------------------+
| BMail3     | Mail3            | Regular          | Deletable            |
+------------+------------------+------------------+----------------------+
| BMail4     | Mail4            | Urgent           | Deletable            |
+------------+------------------+------------------+----------------------+
| BMail5     | Mail5            | Regular          | Deletable, No Body   |
+------------+------------------+------------------+----------------------+
| BMail6     | Mail6            | Urgent           | Deletable            |
+------------+------------------+------------------+----------------------+
| BMail7     | Mail7            | Regular          | Deletable            |
+------------+------------------+------------------+----------------------+

Test Parameters
---------------

+-------------------+-------------------------+------------------------------------------------------------------+
| Parameter         | Description             | Usage                                                            |
+===================+=========================+==================================================================+
| Total_BMails      | Total number of BMails  | Used to validate complete BMail reception                       |
+-------------------+-------------------------+------------------------------------------------------------------+
| Total_Urgent_BMails| Total urgent BMails    | Used to validate urgent message filtering                       |
+-------------------+-------------------------+------------------------------------------------------------------+
| Service1          | Primary test service    | Main service for BMail testing                                  |
+-------------------+-------------------------+------------------------------------------------------------------+
| Service2          | Secondary test service  | Additional service for cross-service testing                    |
+-------------------+-------------------------+------------------------------------------------------------------+

6. Exception Handling
======================

The test suite handles the following exceptions:

* **BmailException**: BMail-specific operational errors
* **NoSuchElementException**: Missing BMail elements
* **IllegalArgumentException**: Invalid parameter values
* **General Exception**: Catch-all for unexpected errors
