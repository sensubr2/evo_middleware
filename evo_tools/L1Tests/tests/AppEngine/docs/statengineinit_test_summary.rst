..
   Copyright (c) Synamedia Limited 2025

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with any
   other associated intellectual property rights are vested in Synamedia
   Limited and may not be used except in accordance with the terms of the
   licence that you have entered into with Synamedia Limited. Use of this
   material without an express license from Synamedia Limited shall be an
   infringement of copyright and any other intellectual property rights that
   may be incorporated with this material.

.. _statengineinit_test_summary:

=========================================================
statengineinitTest.cpp — L1 Test Cases Summary
=========================================================

Component Under Test
--------------------

:File:      ``engine/AppEngine/code/statengineinit.c``
:Header:    ``engine/AppEngine/include/statengineinit.h``
:Component: AppEngine

The file-under-test provides the public API
``ENGAPIStatisticsEngineGetChannelLcnList`` and the static helper
``PopulateSEListParamFromChannelType``.  Together they query the Statistics
Engine for an ordered list of Logical Channel Numbers (LCNs), either the
most-watched or recently-watched channel list.

Test Suite Overview
-------------------

This test suite validates the ``ENGAPIStatisticsEngineGetChannelLcnList``
function and exercises the static helper
``PopulateSEListParamFromChannelType`` indirectly.  It covers NULL-pointer
guards, zero-count rejection, unknown list-type rejection, successful
retrieval for both list types, error propagation from the Statistics Engine
query API (``SESTATUS_ERROR`` and ``SESTATUS_TABLE_EMPTY``), count-capping
at ``SE_MAX_MOST_WATCHED_CHANNELS`` (20) and
``SE_MAX_RECENT_WATCHED_CHANNELS`` (10), verification of the
``SE_LIST_PARAM`` fields populated by the helper, and propagation of the
active user ID into ``SE_LIST_PARAM.list_user_id``.

External dependencies mocked:

* ``SECONFIGAPI_GetConfigParam`` — active user-ID retrieval
  (``AppEngine_stateengineinitMock``)
* ``SEQUERYAPI_GetList`` — Statistics Engine LCN list query
  (``AppEngine_OwrParserMock``)

Test Cases
----------

.. table::
   :widths: 5 40 35 10 10

   +------+-----------------------------------------------------+--------------------------------------------------+----------------+-----------+
   | TC # | Test Case Name                                      | Scenario                                         | Expected       | Type      |
   |      |                                                     |                                                  | Result         |           |
   +======+=====================================================+==================================================+================+===========+
   | 1    | GetChannelLcnList_NullCount_TestNegative            | count == NULL; lcn_list is a valid buffer.       | Returns ERROR  | Negative  |
   |      |                                                     | Function must guard without touching lcn_list.   |                |           |
   +------+-----------------------------------------------------+--------------------------------------------------+----------------+-----------+
   | 2    | GetChannelLcnList_NullLcnList_TestNegative          | lcn_list == NULL; count is valid.                | Returns ERROR  | Negative  |
   |      |                                                     | Output-buffer NULL check must fire first.        |                |           |
   +------+-----------------------------------------------------+--------------------------------------------------+----------------+-----------+
   | 3    | GetChannelLcnList_ZeroCount_TestNegative            | *count == 0; both pointers valid.                | Returns ERROR  | Negative  |
   |      |                                                     | Zero maximum disallowed before any query.        |                |           |
   +------+-----------------------------------------------------+--------------------------------------------------+----------------+-----------+
   | 4    | GetChannelLcnList_UnknownListType_TestNegative      | list_type == (SE_CHANNEL_LIST_TYPE)99;           | Returns ERROR  | Negative  |
   |      |                                                     | unsupported value propagated from helper.        | No GetList call|           |
   +------+-----------------------------------------------------+--------------------------------------------------+----------------+-----------+
   | 5    | GetChannelLcnList_MostWatchedSuccess_TestPositive   | MOST_WATCHED; SEQUERYAPI_GetList returns          | Returns OK;    | Positive  |
   |      |                                                     | SESTATUS_OK with num_items = 5.                  | *count == 5    |           |
   +------+-----------------------------------------------------+--------------------------------------------------+----------------+-----------+
   | 6    | GetChannelLcnList_RecentWatchedSuccess_TestPositive | RECENT_WATCHED; SEQUERYAPI_GetList returns        | Returns OK;    | Positive  |
   |      |                                                     | SESTATUS_OK with num_items = 3.                  | *count == 3    |           |
   +------+-----------------------------------------------------+--------------------------------------------------+----------------+-----------+
   | 7    | GetChannelLcnList_QueryApiError_TestNegative        | SEQUERYAPI_GetList returns SESTATUS_ERROR.        | Returns ERROR; | Negative  |
   |      |                                                     | Non-OK status must propagate as ERROR.           | *count == 0    |           |
   +------+-----------------------------------------------------+--------------------------------------------------+----------------+-----------+
   | 8    | GetChannelLcnList_QueryApiTableEmpty_TestNegative   | SEQUERYAPI_GetList returns SESTATUS_TABLE_EMPTY.  | Returns ERROR; | Negative  |
   |      |                                                     | Implementation treats this as error (not OK).    | *count == 0    |           |
   +------+-----------------------------------------------------+--------------------------------------------------+----------------+-----------+
   | 9    | GetChannelLcnList_MostWatchedCountCapped_TestPositive| *count == 25 (> SE_MAX_MOST_WATCHED_CHANNELS).  | num_items      | Positive  |
   |      |                                                     | Helper must cap max_count at 20.                 | captured == 20 |           |
   +------+-----------------------------------------------------+--------------------------------------------------+----------------+-----------+
   | 10   | GetChannelLcnList_RecentWatchedCountCapped_TestPositive| *count == 15 (> SE_MAX_RECENT_WATCHED_CHANNELS).| num_items     | Positive  |
   |      |                                                     | Helper must cap max_count at 10.                 | captured == 10 |           |
   +------+-----------------------------------------------------+--------------------------------------------------+----------------+-----------+
   | 11   | GetChannelLcnList_MostWatchedListParamFields_TestPositive| SE_LIST_PARAM captured via SaveArgPointee.   | list_type ==   | Positive  |
   |      |                                                     | Verifies list_type, sort_type, sort_order,       | MOST_WATCHED;  |           |
   |      |                                                     | filter for MOST_WATCHED.                         | sort_type ==   |           |
   |      |                                                     |                                                  | RANK; order == |           |
   |      |                                                     |                                                  | DESCENDING;    |           |
   |      |                                                     |                                                  | filter ==      |           |
   |      |                                                     |                                                  | NON_RADIO      |           |
   +------+-----------------------------------------------------+--------------------------------------------------+----------------+-----------+
   | 12   | GetChannelLcnList_RecentWatchedListParamFields_TestPositive| SE_LIST_PARAM captured via SaveArgPointee. | list_type ==  | Positive  |
   |      |                                                     | Verifies list_type, sort_type, sort_order,       | RECENT_WATCHED;|           |
   |      |                                                     | filter for RECENT_WATCHED.                       | sort_type ==   |           |
   |      |                                                     |                                                  | TIME; order == |           |
   |      |                                                     |                                                  | DESCENDING;    |           |
   |      |                                                     |                                                  | filter ==      |           |
   |      |                                                     |                                                  | NON_RADIO      |           |
   +------+-----------------------------------------------------+--------------------------------------------------+----------------+-----------+
   | 13   | GetChannelLcnList_UserIdPropagatedToListParam_TestPositive| SECONFIGAPI_GetConfigParam injects user_id | list_user_id   | Positive  |
   |      |                                                     | = 7 via Invoke; SE_LIST_PARAM.list_user_id       | == 7           |           |
   |      |                                                     | verified via SaveArgPointee.                     |                |           |
   +------+-----------------------------------------------------+--------------------------------------------------+----------------+-----------+
   | 14   | GetChannelLcnList_QueryApiReturnsZeroItems_TestPositive| SEQUERYAPI_GetList returns SESTATUS_OK with    | Returns OK;    | Positive  |
   |      |                                                     | num_items = 0. Zero items is valid success.      | *count == 0    |           |
   +------+-----------------------------------------------------+--------------------------------------------------+----------------+-----------+

**Total Test Cases: 14**
