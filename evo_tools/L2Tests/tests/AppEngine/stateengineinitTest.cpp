/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * stateengineinitTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 2026-07-31
 *
 * @brief L2 component integration tests for
 *        AppEngine/code/statengineinit.c
 *
 *        Covers:
 *          - ENGAPIStatisticsEngineGetChannelLcnList
 *            (PopulateSEListParamFromChannelType is exercised indirectly)
 *
 *        Only external component dependencies are mocked
 *        (MHC_STATISTICS_ENGINE and Core_4_0).  statengineinit.c is
 *        compiled as real code from src.mk and is NOT mocked.
 *
 * Key implementation notes
 * ------------------------
 * * SECONFIGAPI_GetConfigParam is called once per
 *   ENGAPIStatisticsEngineGetChannelLcnList call that reaches
 *   PopulateSEListParamFromChannelType (all non-NULL / non-zero paths).
 *   Each test sets up an EXPECT_CALL accordingly.
 *
 * * SEQUERYAPI_GetList is called once per successful
 *   PopulateSEListParamFromChannelType execution.  Tests that expect an
 *   ERROR from PopulateSEListParamFromChannelType (unsupported list_type)
 *   must NOT set up SEQUERYAPI_GetList.
 *
 * * SE_MAX_MOST_WATCHED_CHANNELS  = 20   (sequery.h, PR #1767)
 * * SE_MAX_RECENT_WATCHED_CHANNELS = 10  (sequery.h, PR #1767)
 */

#include "stateengineinitTest.h"

/* ------------------------------------------------------------------ */
/* AppEngineStatEngineInitMultiMock implementation                     */
/* ------------------------------------------------------------------ */
AppEngineStatEngineInitMultiMock::AppEngineStatEngineInitMultiMock()
    : Core_4_0CommonMock(),
      MHC_STATISTICS_ENGINECommonMock() {}

AppEngineStatEngineInitMultiMock::~AppEngineStatEngineInitMultiMock() {}

/* ------------------------------------------------------------------ */
/* AppEngineStatEngineInitTest fixture implementation                  */
/* ------------------------------------------------------------------ */

void AppEngineStatEngineInitTest::SetUp() {}

void AppEngineStatEngineInitTest::TearDown() {}

MHC_STATISTICS_ENGINECommonMock&
AppEngineStatEngineInitTest::GetStatEngineMock()
{
    return GetInstance<AppEngineStatEngineInitMultiMock>();
}

Core_4_0CommonMock&
AppEngineStatEngineInitTest::GetCoreMock()
{
    return GetInstance<AppEngineStatEngineInitMultiMock>();
}

/****************************************************************************
 * Tests for ENGAPIStatisticsEngineGetChannelLcnList
 *
 * ENGAPIStatisticsEngineGetChannelLcnList retrieves an ordered list of
 * LCNs from the Statistics Engine for a specified channel list type.
 *
 * Key behaviour:
 *   1. Returns ERROR immediately if lcn_list == NULL.
 *   2. Returns ERROR immediately if count == NULL.
 *   3. Stores *count as capped_max, sets *count = 0, returns ERROR
 *      if capped_max == 0.
 *   4. Calls PopulateSEListParamFromChannelType; returns ERROR if it
 *      fails (unknown list_type).
 *   5. Calls SEQUERYAPI_GetList; on SESTATUS_OK sets *count = num_items
 *      and returns OK.  Any other SESTATUS returns ERROR.
 *   6. PopulateSEListParamFromChannelType always calls
 *      SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID, ...) once.
 *   7. max_count is capped to SE_MAX_MOST_WATCHED_CHANNELS (20) for
 *      MOST_WATCHED and SE_MAX_RECENT_WATCHED_CHANNELS (10) for
 *      RECENT_WATCHED.
 ****************************************************************************/

/*
 * @Test Case Number: 1
 * @brief Negative - count pointer is NULL: function returns ERROR
 *        immediately without calling any mock.
 * @details The NULL guard on count is checked before lcn_list.
 *          No SE API calls are expected.
 * @param[in]  : count == NULL, lcn_list is valid buffer
 * @return     : ERROR
 */
TEST_F(AppEngineStatEngineInitTest,
    ENGAPIStatisticsEngineGetChannelLcnList_NullCountTestNegative)
{
    STATUS result;
    USHORT lcn_buf[10] = {0};

    /* No mock calls expected — NULL guard fires before any SE API */

    /* Act */
    result = ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_MOST_WATCHED, NULL, lcn_buf);

    /* Assert */
    EXPECT_EQ(result, ERROR);
}

/*
 * @Test Case Number: 2
 * @brief Negative - lcn_list pointer is NULL: function returns ERROR
 *        immediately without calling any mock.
 * @details lcn_list is the first NULL guard checked.
 *          No SE API calls are expected.
 * @param[in]  : count is valid, lcn_list == NULL
 * @return     : ERROR
 */
TEST_F(AppEngineStatEngineInitTest,
    ENGAPIStatisticsEngineGetChannelLcnList_NullLcnListTestNegative)
{
    STATUS result;
    USHORT count = 5;

    /* No mock calls expected — NULL guard fires before any SE API */

    /* Act */
    result = ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_MOST_WATCHED, &count, NULL);

    /* Assert */
    EXPECT_EQ(result, ERROR);
}

/*
 * @Test Case Number: 3
 * @brief Negative - *count == 0 on entry: function returns ERROR
 *        after storing capped_max = 0.
 * @details capped_max is set from *count (0), then *count is reset to 0.
 *          The zero-count guard fires before PopulateSEListParamFromChannelType.
 *          No SE API calls are expected.
 * @param[in]  : count == 0, lcn_list is valid buffer
 * @return     : ERROR
 */
TEST_F(AppEngineStatEngineInitTest,
    ENGAPIStatisticsEngineGetChannelLcnList_ZeroCountTestNegative)
{
    STATUS result;
    USHORT count = 0;
    USHORT lcn_buf[10] = {0};

    /* No mock calls expected — zero count guard fires early */

    /* Act */
    result = ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_MOST_WATCHED, &count, lcn_buf);

    /* Assert */
    EXPECT_EQ(result, ERROR);
}

/*
 * @Test Case Number: 4
 * @brief Negative - unsupported list_type (99): PopulateSEListParamFromChannelType
 *        returns ERROR causing the function to return ERROR.
 * @details SECONFIGAPI_GetConfigParam is called once (inside
 *          PopulateSEListParamFromChannelType before the switch).
 *          SEQUERYAPI_GetList must NOT be called.
 * @param[in]  : list_type = (SE_CHANNEL_LIST_TYPE)99 (unknown)
 * @return     : ERROR
 */
TEST_F(AppEngineStatEngineInitTest,
    ENGAPIStatisticsEngineGetChannelLcnList_UnsupportedListTypeTestNegative)
{
    STATUS result;
    USHORT count    = 5;
    USHORT lcn_buf[10] = {0};

    /* SECONFIGAPI_GetConfigParam called once (user-id fetch in helper) */
    EXPECT_CALL(GetStatEngineMock(),
        SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID, testing::_))
        .Times(1)
        .WillOnce(testing::Return(SESTATUS_OK));

    /* SEQUERYAPI_GetList must NOT be called */

    /* Act */
    result = ENGAPIStatisticsEngineGetChannelLcnList(
        (SE_CHANNEL_LIST_TYPE)99, &count, lcn_buf);

    /* Assert */
    EXPECT_EQ(result, ERROR);
}

/*
 * @Test Case Number: 5
 * @brief Positive - MOST_WATCHED + SEQUERYAPI_GetList returns SESTATUS_OK
 *        with 5 items: function returns OK and *count == 5.
 * @details Full integration path:
 *          ENGAPIStatisticsEngineGetChannelLcnList
 *            → PopulateSEListParamFromChannelType (MOST_WATCHED_CHANNEL)
 *            → SECONFIGAPI_GetConfigParam (user_id = 1)
 *            → SEQUERYAPI_GetList (SESTATUS_OK, num_items = 5)
 *          lcn_list is populated by the mock via SaveArg / DoAll.
 * @param[in]  : list_type = MOST_WATCHED, count = 10
 * @return     : OK, *count = 5
 */
TEST_F(AppEngineStatEngineInitTest,
    ENGAPIStatisticsEngineGetChannelLcnList_MostWatchedGetListOKTestPositive)
{
    STATUS result;
    USHORT count    = 10;
    USHORT lcn_buf[10] = {0};

    /* SECONFIGAPI_GetConfigParam: set user_id = 1 */
    EXPECT_CALL(GetStatEngineMock(),
        SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::Invoke([](SE_CFG_TYPE, void *p) {
                *static_cast<SEUBYTE*>(p) = (SEUBYTE)1;
            }),
            testing::Return(SESTATUS_OK)));

    /* SEQUERYAPI_GetList: return 5 items */
    EXPECT_CALL(GetStatEngineMock(),
        SEQUERYAPI_GetList(testing::_, (SEUSHORT)0, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArgs<2>(testing::Invoke(
                [](SEUSHORT *num) { *num = (SEUSHORT)5; })),
            testing::Return(SESTATUS_OK)));

    /* Act */
    result = ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_MOST_WATCHED, &count, lcn_buf);

    /* Assert */
    EXPECT_EQ(result, OK);
    EXPECT_EQ(count, (USHORT)5);
}

/*
 * @Test Case Number: 6
 * @brief Positive - RECENT_WATCHED + SEQUERYAPI_GetList returns SESTATUS_OK
 *        with 3 items: function returns OK and *count == 3.
 * @details Integration path for the RECENT_WATCHED channel type.
 * @param[in]  : list_type = RECENT_WATCHED, count = 8
 * @return     : OK, *count = 3
 */
TEST_F(AppEngineStatEngineInitTest,
    ENGAPIStatisticsEngineGetChannelLcnList_RecentWatchedGetListOKTestPositive)
{
    STATUS result;
    USHORT count    = 8;
    USHORT lcn_buf[10] = {0};

    /* SECONFIGAPI_GetConfigParam: set user_id = 2 */
    EXPECT_CALL(GetStatEngineMock(),
        SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::Invoke([](SE_CFG_TYPE, void *p) {
                *static_cast<SEUBYTE*>(p) = (SEUBYTE)2;
            }),
            testing::Return(SESTATUS_OK)));

    /* SEQUERYAPI_GetList: return 3 items */
    EXPECT_CALL(GetStatEngineMock(),
        SEQUERYAPI_GetList(testing::_, (SEUSHORT)0, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArgs<2>(testing::Invoke(
                [](SEUSHORT *num) { *num = (SEUSHORT)3; })),
            testing::Return(SESTATUS_OK)));

    /* Act */
    result = ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_RECENT_WATCHED, &count, lcn_buf);

    /* Assert */
    EXPECT_EQ(result, OK);
    EXPECT_EQ(count, (USHORT)3);
}

/*
 * @Test Case Number: 7
 * @brief Negative - SEQUERYAPI_GetList returns SESTATUS_ERROR: function
 *        returns ERROR and *count remains 0.
 * @details Error propagation from the SE backend through the API layer.
 * @param[in]  : list_type = MOST_WATCHED, SEQUERYAPI_GetList → SESTATUS_ERROR
 * @return     : ERROR, *count = 0
 */
TEST_F(AppEngineStatEngineInitTest,
    ENGAPIStatisticsEngineGetChannelLcnList_GetListReturnsErrorTestNegative)
{
    STATUS result;
    USHORT count    = 5;
    USHORT lcn_buf[10] = {0};

    EXPECT_CALL(GetStatEngineMock(),
        SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID, testing::_))
        .Times(1)
        .WillOnce(testing::Return(SESTATUS_OK));

    EXPECT_CALL(GetStatEngineMock(),
        SEQUERYAPI_GetList(testing::_, (SEUSHORT)0, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(SESTATUS_ERROR));

    /* Act */
    result = ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_MOST_WATCHED, &count, lcn_buf);

    /* Assert */
    EXPECT_EQ(result, ERROR);
    EXPECT_EQ(count, (USHORT)0);
}

/*
 * @Test Case Number: 8
 * @brief Negative - SEQUERYAPI_GetList returns SESTATUS_TABLE_EMPTY (3):
 *        function returns ERROR (only SESTATUS_OK maps to OK).
 * @details SESTATUS_TABLE_EMPTY is a valid StatEngine status that is NOT
 *          SESTATUS_OK, so the function must return ERROR.
 * @param[in]  : list_type = MOST_WATCHED, SEQUERYAPI_GetList →
 *               SESTATUS_TABLE_EMPTY
 * @return     : ERROR
 */
TEST_F(AppEngineStatEngineInitTest,
    ENGAPIStatisticsEngineGetChannelLcnList_GetListTableEmptyTestNegative)
{
    STATUS result;
    USHORT count    = 5;
    USHORT lcn_buf[10] = {0};

    EXPECT_CALL(GetStatEngineMock(),
        SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID, testing::_))
        .Times(1)
        .WillOnce(testing::Return(SESTATUS_OK));

    EXPECT_CALL(GetStatEngineMock(),
        SEQUERYAPI_GetList(testing::_, (SEUSHORT)0, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(SESTATUS_TABLE_EMPTY));

    /* Act */
    result = ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_MOST_WATCHED, &count, lcn_buf);

    /* Assert: SESTATUS_TABLE_EMPTY != SESTATUS_OK → ERROR */
    EXPECT_EQ(result, ERROR);
}

/*
 * @Test Case Number: 9
 * @brief Positive - *count > SE_MAX_MOST_WATCHED_CHANNELS (20): num_items
 *        passed to SEQUERYAPI_GetList is capped at 20.
 * @details When the caller requests more items than the maximum supported
 *          for MOST_WATCHED (20), the cap is enforced inside
 *          PopulateSEListParamFromChannelType.  SEQUERYAPI_GetList sees
 *          num_items = 20 on entry.  It returns 20 items.
 * @param[in]  : list_type = MOST_WATCHED, *count = 25
 * @return     : OK, *count = 20
 */
TEST_F(AppEngineStatEngineInitTest,
    ENGAPIStatisticsEngineGetChannelLcnList_MostWatchedCountCappedTestPositive)
{
    STATUS result;
    USHORT count    = 25;
    USHORT lcn_buf[25] = {0};
    SEUSHORT captured_num_items = 0;

    EXPECT_CALL(GetStatEngineMock(),
        SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID, testing::_))
        .Times(1)
        .WillOnce(testing::Return(SESTATUS_OK));

    /* Capture num_items to verify it was capped at 20 */
    EXPECT_CALL(GetStatEngineMock(),
        SEQUERYAPI_GetList(testing::_, (SEUSHORT)0, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArgs<2>(testing::Invoke(
                [&captured_num_items](SEUSHORT *num) {
                    captured_num_items = *num;
                    *num = (SEUSHORT)SE_MAX_MOST_WATCHED_CHANNELS;
                })),
            testing::Return(SESTATUS_OK)));

    /* Act */
    result = ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_MOST_WATCHED, &count, lcn_buf);

    /* Assert: cap was applied, SEQUERYAPI_GetList saw num_items == 20 */
    EXPECT_EQ(result, OK);
    EXPECT_EQ(captured_num_items, (SEUSHORT)SE_MAX_MOST_WATCHED_CHANNELS);
    EXPECT_EQ(count, (USHORT)SE_MAX_MOST_WATCHED_CHANNELS);
}

/*
 * @Test Case Number: 10
 * @brief Positive - *count > SE_MAX_RECENT_WATCHED_CHANNELS (10): num_items
 *        passed to SEQUERYAPI_GetList is capped at 10.
 * @details When the caller requests more items than the maximum supported
 *          for RECENT_WATCHED (10), the cap is enforced inside
 *          PopulateSEListParamFromChannelType.
 * @param[in]  : list_type = RECENT_WATCHED, *count = 15
 * @return     : OK, *count = 10
 */
TEST_F(AppEngineStatEngineInitTest,
    ENGAPIStatisticsEngineGetChannelLcnList_RecentWatchedCountCappedTestPositive)
{
    STATUS result;
    USHORT count    = 15;
    USHORT lcn_buf[15] = {0};
    SEUSHORT captured_num_items = 0;

    EXPECT_CALL(GetStatEngineMock(),
        SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID, testing::_))
        .Times(1)
        .WillOnce(testing::Return(SESTATUS_OK));

    /* Capture num_items to verify it was capped at 10 */
    EXPECT_CALL(GetStatEngineMock(),
        SEQUERYAPI_GetList(testing::_, (SEUSHORT)0, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArgs<2>(testing::Invoke(
                [&captured_num_items](SEUSHORT *num) {
                    captured_num_items = *num;
                    *num = (SEUSHORT)SE_MAX_RECENT_WATCHED_CHANNELS;
                })),
            testing::Return(SESTATUS_OK)));

    /* Act */
    result = ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_RECENT_WATCHED, &count, lcn_buf);

    /* Assert: cap was applied, SEQUERYAPI_GetList saw num_items == 10 */
    EXPECT_EQ(result, OK);
    EXPECT_EQ(captured_num_items, (SEUSHORT)SE_MAX_RECENT_WATCHED_CHANNELS);
    EXPECT_EQ(count, (USHORT)SE_MAX_RECENT_WATCHED_CHANNELS);
}

/*
 * @Test Case Number: 11
 * @brief Positive - MOST_WATCHED type: verify SE_LIST_PARAM fields are
 *        list_type = MOST_WATCHED_CHANNEL, sort_type = SE_LIST_SORT_TYPE_RANK,
 *        sort_order = DESCENDING, filter = NON_RADIO_CHANNELS.
 * @details PopulateSEListParamFromChannelType must fill the SE_LIST_PARAM
 *          struct correctly for the MOST_WATCHED list type.  The struct is
 *          copied via SaveArgPointee during the SEQUERYAPI_GetList mock call.
 * @param[in]  : list_type = MOST_WATCHED, count = 5
 * @return     : OK; SE_LIST_PARAM fields match expected values
 */
TEST_F(AppEngineStatEngineInitTest,
    ENGAPIStatisticsEngineGetChannelLcnList_MostWatchedParamVerifyTestPositive)
{
    STATUS result;
    USHORT count    = 5;
    USHORT lcn_buf[10] = {0};
    SE_LIST_PARAM captured_param = {};

    EXPECT_CALL(GetStatEngineMock(),
        SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID, testing::_))
        .Times(1)
        .WillOnce(testing::Return(SESTATUS_OK));

    /* Copy the SE_LIST_PARAM struct during the mock call for safe inspection */
    EXPECT_CALL(GetStatEngineMock(),
        SEQUERYAPI_GetList(testing::_, (SEUSHORT)0, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SaveArgPointee<0>(&captured_param),
            testing::WithArgs<2>(testing::Invoke(
                [](SEUSHORT *num) { *num = (SEUSHORT)5; })),
            testing::Return(SESTATUS_OK)));

    /* Act */
    result = ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_MOST_WATCHED, &count, lcn_buf);

    /* Assert: function succeeds and SE_LIST_PARAM fields are correct */
    EXPECT_EQ(result, OK);
    EXPECT_EQ(captured_param.list_type,  MOST_WATCHED_CHANNEL);
    EXPECT_EQ(captured_param.sort_type,  SE_LIST_SORT_TYPE_RANK);
    EXPECT_EQ(captured_param.sort_order, DESCENDING);
    EXPECT_EQ(captured_param.filter,     NON_RADIO_CHANNELS);
}

/*
 * @Test Case Number: 12
 * @brief Positive - RECENT_WATCHED type: verify SE_LIST_PARAM fields are
 *        list_type = RECENT_WATCHED_CHANNEL, sort_type = SE_LIST_SORT_TYPE_TIME.
 * @details PopulateSEListParamFromChannelType must fill the SE_LIST_PARAM
 *          struct correctly for the RECENT_WATCHED list type.
 * @param[in]  : list_type = RECENT_WATCHED, count = 5
 * @return     : OK; SE_LIST_PARAM.list_type == RECENT_WATCHED_CHANNEL,
 *               sort_type == SE_LIST_SORT_TYPE_TIME
 */
TEST_F(AppEngineStatEngineInitTest,
    ENGAPIStatisticsEngineGetChannelLcnList_RecentWatchedParamVerifyTestPositive)
{
    STATUS result;
    USHORT count    = 5;
    USHORT lcn_buf[10] = {0};
    SE_LIST_PARAM captured_param = {};

    EXPECT_CALL(GetStatEngineMock(),
        SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID, testing::_))
        .Times(1)
        .WillOnce(testing::Return(SESTATUS_OK));

    /* Copy the SE_LIST_PARAM struct during the mock call for safe inspection */
    EXPECT_CALL(GetStatEngineMock(),
        SEQUERYAPI_GetList(testing::_, (SEUSHORT)0, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SaveArgPointee<0>(&captured_param),
            testing::WithArgs<2>(testing::Invoke(
                [](SEUSHORT *num) { *num = (SEUSHORT)5; })),
            testing::Return(SESTATUS_OK)));

    /* Act */
    result = ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_RECENT_WATCHED, &count, lcn_buf);

    /* Assert: function succeeds and RECENT_WATCHED fields are correct */
    EXPECT_EQ(result, OK);
    EXPECT_EQ(captured_param.list_type,  RECENT_WATCHED_CHANNEL);
    EXPECT_EQ(captured_param.sort_type,  SE_LIST_SORT_TYPE_TIME);
    EXPECT_EQ(captured_param.sort_order, DESCENDING);
    EXPECT_EQ(captured_param.filter,     NON_RADIO_CHANNELS);
}

/*
 * @Test Case Number: 13
 * @brief Positive - SE_LIST_PARAM.list_user_id is set from the value
 *        returned via SECONFIGAPI_GetConfigParam.
 * @details PopulateSEListParamFromChannelType populates list_user_id from
 *          SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID, ...).  Verify the
 *          value actually propagates into the SE_LIST_PARAM passed to
 *          SEQUERYAPI_GetList.
 * @param[in]  : SECONFIGAPI_GetConfigParam writes user_id = 7
 * @return     : OK; captured SE_LIST_PARAM.list_user_id == 7
 */
TEST_F(AppEngineStatEngineInitTest,
    ENGAPIStatisticsEngineGetChannelLcnList_UserIdSetFromConfigParamTestPositive)
{
    STATUS result;
    USHORT count    = 5;
    USHORT lcn_buf[10] = {0};
    SE_LIST_PARAM captured_param = {};
    const SEUBYTE expected_user_id = (SEUBYTE)7;

    /* SECONFIGAPI_GetConfigParam writes user_id = 7 */
    EXPECT_CALL(GetStatEngineMock(),
        SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::Invoke([expected_user_id](SE_CFG_TYPE, void *p) {
                *static_cast<SEUBYTE*>(p) = expected_user_id;
            }),
            testing::Return(SESTATUS_OK)));

    /* Copy the SE_LIST_PARAM struct during the mock call to inspect list_user_id */
    EXPECT_CALL(GetStatEngineMock(),
        SEQUERYAPI_GetList(testing::_, (SEUSHORT)0, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SaveArgPointee<0>(&captured_param),
            testing::WithArgs<2>(testing::Invoke(
                [](SEUSHORT *num) { *num = (SEUSHORT)5; })),
            testing::Return(SESTATUS_OK)));

    /* Act */
    result = ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_MOST_WATCHED, &count, lcn_buf);

    /* Assert: user_id propagated correctly */
    EXPECT_EQ(result, OK);
    EXPECT_EQ(captured_param.list_user_id, expected_user_id);
}

/*
 * @Test Case Number: 14
 * @brief Positive - SEQUERYAPI_GetList returns SESTATUS_OK with
 *        num_items = 0 (empty result): function returns OK and *count == 0.
 * @details An empty but successful result from the Statistics Engine is
 *          valid.  The function must return OK with *count = 0.
 * @param[in]  : list_type = MOST_WATCHED, count = 5,
 *               SEQUERYAPI_GetList → SESTATUS_OK, num_items = 0
 * @return     : OK, *count = 0
 */
TEST_F(AppEngineStatEngineInitTest,
    ENGAPIStatisticsEngineGetChannelLcnList_GetListOKZeroItemsTestPositive)
{
    STATUS result;
    USHORT count    = 5;
    USHORT lcn_buf[10] = {0};

    EXPECT_CALL(GetStatEngineMock(),
        SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID, testing::_))
        .Times(1)
        .WillOnce(testing::Return(SESTATUS_OK));

    /* Return SESTATUS_OK but num_items stays 0 */
    EXPECT_CALL(GetStatEngineMock(),
        SEQUERYAPI_GetList(testing::_, (SEUSHORT)0, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArgs<2>(testing::Invoke(
                [](SEUSHORT *num) { *num = (SEUSHORT)0; })),
            testing::Return(SESTATUS_OK)));

    /* Act */
    result = ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_MOST_WATCHED, &count, lcn_buf);

    /* Assert: OK with empty result set */
    EXPECT_EQ(result, OK);
    EXPECT_EQ(count, (USHORT)0);
}
