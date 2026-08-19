/*
 * Copyright (c) Synamedia Limited 2025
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
 * statengineinitTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 31-07-2026
 *
 * @brief Unit tests for ENGAPIStatisticsEngineGetChannelLcnList defined
 *        in engine/AppEngine/code/statengineinit.c.
 *        The static helper PopulateSEListParamFromChannelType is exercised
 *        indirectly through ENGAPIStatisticsEngineGetChannelLcnList.
 *
 *        External dependencies mocked:
 *          - SECONFIGAPI_GetConfigParam  (active user-ID retrieval)
 *          - SEQUERYAPI_GetList          (StatEngine LCN list query)
 */

#include "statengineinitMock.h"
#include "owrparserMock.h"

namespace {

/* Mock aggregator combining stateengineinit and owrparser mock classes.
 * stateengineinit mock owns: SECONFIGAPI_GetConfigParam
 * owrparser mock owns:       SEQUERYAPI_GetList                        */
class AppEngineStateEngineInitMocks
    : public ::testing::NiceMock<AppEngine_stateengineinitMock>,
      public ::testing::NiceMock<AppEngine_OwrParserMock>
{
public:
    AppEngineStateEngineInitMocks()  {}
    ~AppEngineStateEngineInitMocks() {}
};

/* Test fixture for ENGAPIStatisticsEngineGetChannelLcnList */
class AppEngineStateEngineInitTest
    : public EvoBaseFixture<AppEngineStateEngineInitMocks>
{
public:
    void SetUp()    {}
    void TearDown() {}
};

} /* namespace */

/*****************************************************************************
 * Unit tests for ENGAPIStatisticsEngineGetChannelLcnList
 *
 * ENGAPIStatisticsEngineGetChannelLcnList:
 *   Retrieves an ordered list of LCNs from the Statistics Engine for the
 *   requested channel list type (most-watched or recently-watched).
 *   Returns ERROR for NULL parameters, zero count, unknown list type, or
 *   SEQUERYAPI_GetList failure; returns OK with updated count on success.
 *****************************************************************************/

/**
 * @Test Case Number: 1
 * @brief Verify that passing count == NULL returns ERROR immediately.
 * @details When count is NULL the function must guard against
 *          dereferencing it and return ERROR without touching lcn_list.
 * @param[in]  list_type = SE_CHANNEL_LIST_TYPE_MOST_WATCHED
 *             count     = NULL
 *             lcn_list  = valid buffer
 * @return ERROR
 */
TEST_F(AppEngineStateEngineInitTest,
       GetChannelLcnList_NullCount_TestNegative)
{
    USHORT lcn_list[10] = {0};

    STATUS result = ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_MOST_WATCHED, NULL, lcn_list);

    EXPECT_EQ(result, ERROR);
}

/**
 * @Test Case Number: 2
 * @brief Verify that passing lcn_list == NULL returns ERROR immediately.
 * @details The function checks lcn_list before any other processing and
 *          must return ERROR when the output buffer pointer is NULL.
 * @param[in]  list_type = SE_CHANNEL_LIST_TYPE_MOST_WATCHED
 *             count     = valid (non-NULL, non-zero)
 *             lcn_list  = NULL
 * @return ERROR
 */
TEST_F(AppEngineStateEngineInitTest,
       GetChannelLcnList_NullLcnList_TestNegative)
{
    USHORT count = 10;

    STATUS result = ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_MOST_WATCHED, &count, NULL);

    EXPECT_EQ(result, ERROR);
}

/**
 * @Test Case Number: 3
 * @brief Verify that *count == 0 on entry returns ERROR.
 * @details After both NULL checks, if the caller supplies a maximum of
 *          zero items the function returns ERROR without querying.
 * @param[in]  list_type = SE_CHANNEL_LIST_TYPE_MOST_WATCHED
 *             *count    = 0
 *             lcn_list  = valid buffer
 * @return ERROR
 */
TEST_F(AppEngineStateEngineInitTest,
       GetChannelLcnList_ZeroCount_TestNegative)
{
    USHORT count = 0;
    USHORT lcn_list[10] = {0};

    STATUS result = ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_MOST_WATCHED, &count, lcn_list);

    EXPECT_EQ(result, ERROR);
}

/**
 * @Test Case Number: 4
 * @brief Verify that an unsupported list_type returns ERROR.
 * @details PopulateSEListParamFromChannelType returns ERROR for unknown
 *          list types; ENGAPIStatisticsEngineGetChannelLcnList must
 *          propagate that as ERROR without calling SEQUERYAPI_GetList.
 * @param[in]  list_type = (SE_CHANNEL_LIST_TYPE)99  (unsupported)
 *             *count    = 5
 *             lcn_list  = valid buffer
 * @return ERROR
 */
TEST_F(AppEngineStateEngineInitTest,
       GetChannelLcnList_UnknownListType_TestNegative)
{
    USHORT count = 5;
    USHORT lcn_list[5] = {0};

    EXPECT_CALL(GetInstance<AppEngine_stateengineinitMock>(),
        SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID, _))
        .Times(1)
        .WillOnce(Return(SESTATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(),
        SEQUERYAPI_GetList(_, _, _, _))
        .Times(0);

    STATUS result = ENGAPIStatisticsEngineGetChannelLcnList(
        (SE_CHANNEL_LIST_TYPE)99, &count, lcn_list);

    EXPECT_EQ(result, ERROR);
}

/**
 * @Test Case Number: 5
 * @brief Verify successful retrieval for SE_CHANNEL_LIST_TYPE_MOST_WATCHED
 *        when SEQUERYAPI_GetList returns SESTATUS_OK with 5 items.
 * @details Happy-path for MOST_WATCHED: SEQUERYAPI_GetList succeeds and
 *          sets num_items = 5. The function must return OK and update
 *          *count to 5.
 * @param[in]  list_type = SE_CHANNEL_LIST_TYPE_MOST_WATCHED
 *             *count    = 10
 *             lcn_list  = valid buffer of 10 USHORTs
 * @return OK; *count == 5
 */
TEST_F(AppEngineStateEngineInitTest,
       GetChannelLcnList_MostWatchedSuccess_TestPositive)
{
    USHORT count = 10;
    USHORT lcn_list[10] = {0};

    EXPECT_CALL(GetInstance<AppEngine_stateengineinitMock>(),
        SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID, _))
        .Times(1)
        .WillOnce(Return(SESTATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(),
        SEQUERYAPI_GetList(_, 0, _, _))
        .Times(1)
        .WillOnce(DoAll(
            SetArgPointee<2>((USHORT)5),
            Return((STATUS)SESTATUS_OK)));

    STATUS result = ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_MOST_WATCHED, &count, lcn_list);

    EXPECT_EQ(result, OK);
    EXPECT_EQ(count, (USHORT)5);
}

/**
 * @Test Case Number: 6
 * @brief Verify successful retrieval for SE_CHANNEL_LIST_TYPE_RECENT_WATCHED
 *        when SEQUERYAPI_GetList returns SESTATUS_OK with 3 items.
 * @details Happy-path for RECENT_WATCHED: SEQUERYAPI_GetList succeeds and
 *          sets num_items = 3. The function must return OK and update
 *          *count to 3.
 * @param[in]  list_type = SE_CHANNEL_LIST_TYPE_RECENT_WATCHED
 *             *count    = 8
 *             lcn_list  = valid buffer of 8 USHORTs
 * @return OK; *count == 3
 */
TEST_F(AppEngineStateEngineInitTest,
       GetChannelLcnList_RecentWatchedSuccess_TestPositive)
{
    USHORT count = 8;
    USHORT lcn_list[8] = {0};

    EXPECT_CALL(GetInstance<AppEngine_stateengineinitMock>(),
        SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID, _))
        .Times(1)
        .WillOnce(Return(SESTATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(),
        SEQUERYAPI_GetList(_, 0, _, _))
        .Times(1)
        .WillOnce(DoAll(
            SetArgPointee<2>((USHORT)3),
            Return((STATUS)SESTATUS_OK)));

    STATUS result = ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_RECENT_WATCHED, &count, lcn_list);

    EXPECT_EQ(result, OK);
    EXPECT_EQ(count, (USHORT)3);
}

/**
 * @Test Case Number: 7
 * @brief Verify that SESTATUS_ERROR from SEQUERYAPI_GetList returns ERROR.
 * @details When SEQUERYAPI_GetList returns SESTATUS_ERROR the function
 *          must return ERROR and leave *count at 0.
 * @param[in]  list_type = SE_CHANNEL_LIST_TYPE_MOST_WATCHED
 *             *count    = 10
 *             lcn_list  = valid buffer
 * @return ERROR; *count == 0
 */
TEST_F(AppEngineStateEngineInitTest,
       GetChannelLcnList_QueryApiError_TestNegative)
{
    USHORT count = 10;
    USHORT lcn_list[10] = {0};

    EXPECT_CALL(GetInstance<AppEngine_stateengineinitMock>(),
        SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID, _))
        .Times(1)
        .WillOnce(Return(SESTATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(),
        SEQUERYAPI_GetList(_, 0, _, _))
        .Times(1)
        .WillOnce(Return((STATUS)SESTATUS_ERROR));

    STATUS result = ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_MOST_WATCHED, &count, lcn_list);

    EXPECT_EQ(result, ERROR);
    EXPECT_EQ(count, (USHORT)0);
}

/**
 * @Test Case Number: 8
 * @brief Verify that SESTATUS_TABLE_EMPTY from SEQUERYAPI_GetList returns
 *        ERROR (not OK).
 * @details The implementation treats every non-SESTATUS_OK return from
 *          SEQUERYAPI_GetList as an error, including SESTATUS_TABLE_EMPTY.
 *          *count must remain 0.
 * @param[in]  list_type = SE_CHANNEL_LIST_TYPE_MOST_WATCHED
 *             *count    = 5
 *             lcn_list  = valid buffer
 * @return ERROR; *count == 0
 */
TEST_F(AppEngineStateEngineInitTest,
       GetChannelLcnList_QueryApiTableEmpty_TestNegative)
{
    USHORT count = 5;
    USHORT lcn_list[5] = {0};

    EXPECT_CALL(GetInstance<AppEngine_stateengineinitMock>(),
        SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID, _))
        .Times(1)
        .WillOnce(Return(SESTATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(),
        SEQUERYAPI_GetList(_, 0, _, _))
        .Times(1)
        .WillOnce(Return((STATUS)SESTATUS_TABLE_EMPTY));

    STATUS result = ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_MOST_WATCHED, &count, lcn_list);

    EXPECT_EQ(result, ERROR);
    EXPECT_EQ(count, (USHORT)0);
}

/**
 * @Test Case Number: 9
 * @brief Verify count is capped at SE_MAX_MOST_WATCHED_CHANNELS (20) when
 *        the caller provides a count larger than 20 for MOST_WATCHED.
 * @details PopulateSEListParamFromChannelType caps max_count at 20 for
 *          MOST_WATCHED. The num_items value passed into SEQUERYAPI_GetList
 *          must therefore be exactly 20 even when the caller requested 25.
 * @param[in]  list_type = SE_CHANNEL_LIST_TYPE_MOST_WATCHED
 *             *count    = 25 (> SE_MAX_MOST_WATCHED_CHANNELS)
 *             lcn_list  = valid buffer of 25 USHORTs
 * @return ERROR (SESTATUS_ERROR returned by stub to keep test focused on cap)
 *         num_items captured == 20
 */
TEST_F(AppEngineStateEngineInitTest,
       GetChannelLcnList_MostWatchedCountCapped_TestPositive)
{
    USHORT   count    = 25;
    USHORT   lcn_list[25] = {0};
    USHORT   captured_num_items = 0;

    EXPECT_CALL(GetInstance<AppEngine_stateengineinitMock>(),
        SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID, _))
        .Times(1)
        .WillOnce(Return(SESTATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(),
        SEQUERYAPI_GetList(_, 0, _, _))
        .Times(1)
        .WillOnce(DoAll(
            SaveArgPointee<2>(&captured_num_items),
            Return((STATUS)SESTATUS_ERROR)));

    (void)ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_MOST_WATCHED, &count, lcn_list);

    EXPECT_EQ(captured_num_items, (USHORT)SE_MAX_MOST_WATCHED_CHANNELS);
}

/**
 * @Test Case Number: 10
 * @brief Verify count is capped at SE_MAX_RECENT_WATCHED_CHANNELS (10)
 *        when the caller provides a count larger than 10 for RECENT_WATCHED.
 * @details PopulateSEListParamFromChannelType caps max_count at 10 for
 *          RECENT_WATCHED. The num_items value passed into SEQUERYAPI_GetList
 *          must therefore be exactly 10 even when the caller requested 15.
 * @param[in]  list_type = SE_CHANNEL_LIST_TYPE_RECENT_WATCHED
 *             *count    = 15 (> SE_MAX_RECENT_WATCHED_CHANNELS)
 *             lcn_list  = valid buffer of 15 USHORTs
 * @return ERROR (SESTATUS_ERROR returned by stub to keep test focused on cap)
 *         num_items captured == 10
 */
TEST_F(AppEngineStateEngineInitTest,
       GetChannelLcnList_RecentWatchedCountCapped_TestPositive)
{
    USHORT   count    = 15;
    USHORT   lcn_list[15] = {0};
    USHORT   captured_num_items = 0;

    EXPECT_CALL(GetInstance<AppEngine_stateengineinitMock>(),
        SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID, _))
        .Times(1)
        .WillOnce(Return(SESTATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(),
        SEQUERYAPI_GetList(_, 0, _, _))
        .Times(1)
        .WillOnce(DoAll(
            SaveArgPointee<2>(&captured_num_items),
            Return((STATUS)SESTATUS_ERROR)));

    (void)ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_RECENT_WATCHED, &count, lcn_list);

    EXPECT_EQ(captured_num_items, (USHORT)SE_MAX_RECENT_WATCHED_CHANNELS);
}

/**
 * @Test Case Number: 11
 * @brief Verify SE_LIST_PARAM fields for SE_CHANNEL_LIST_TYPE_MOST_WATCHED.
 * @details For MOST_WATCHED, PopulateSEListParamFromChannelType must set:
 *            list_type  = MOST_WATCHED_CHANNEL
 *            sort_type  = SE_LIST_SORT_TYPE_RANK
 *            sort_order = DESCENDING
 *            filter     = NON_RADIO_CHANNELS
 * @param[in]  list_type = SE_CHANNEL_LIST_TYPE_MOST_WATCHED
 *             *count    = 10
 *             lcn_list  = valid buffer
 * @return ERROR (SESTATUS_ERROR used to isolate param verification)
 *         SE_LIST_PARAM fields validated via SaveArgPointee
 */
TEST_F(AppEngineStateEngineInitTest,
       GetChannelLcnList_MostWatchedListParamFields_TestPositive)
{
    USHORT        count = 10;
    USHORT        lcn_list[10] = {0};
    SE_LIST_PARAM captured_param;

    memset(&captured_param, 0xFF, sizeof(captured_param));

    EXPECT_CALL(GetInstance<AppEngine_stateengineinitMock>(),
        SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID, _))
        .Times(1)
        .WillOnce(Return(SESTATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(),
        SEQUERYAPI_GetList(_, 0, _, _))
        .Times(1)
        .WillOnce(DoAll(
            SaveArgPointee<0>(&captured_param),
            Return((STATUS)SESTATUS_ERROR)));

    (void)ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_MOST_WATCHED, &count, lcn_list);

    EXPECT_EQ(captured_param.list_type,  MOST_WATCHED_CHANNEL);
    EXPECT_EQ(captured_param.sort_type,  SE_LIST_SORT_TYPE_RANK);
    EXPECT_EQ(captured_param.sort_order, DESCENDING);
    EXPECT_EQ(captured_param.filter,     NON_RADIO_CHANNELS);
}

/**
 * @Test Case Number: 12
 * @brief Verify SE_LIST_PARAM fields for SE_CHANNEL_LIST_TYPE_RECENT_WATCHED.
 * @details For RECENT_WATCHED, PopulateSEListParamFromChannelType must set:
 *            list_type  = RECENT_WATCHED_CHANNEL
 *            sort_type  = SE_LIST_SORT_TYPE_TIME
 *            sort_order = DESCENDING
 *            filter     = NON_RADIO_CHANNELS
 * @param[in]  list_type = SE_CHANNEL_LIST_TYPE_RECENT_WATCHED
 *             *count    = 8
 *             lcn_list  = valid buffer
 * @return ERROR (SESTATUS_ERROR used to isolate param verification)
 *         SE_LIST_PARAM fields validated via SaveArgPointee
 */
TEST_F(AppEngineStateEngineInitTest,
       GetChannelLcnList_RecentWatchedListParamFields_TestPositive)
{
    USHORT        count = 8;
    USHORT        lcn_list[8] = {0};
    SE_LIST_PARAM captured_param;

    memset(&captured_param, 0xFF, sizeof(captured_param));

    EXPECT_CALL(GetInstance<AppEngine_stateengineinitMock>(),
        SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID, _))
        .Times(1)
        .WillOnce(Return(SESTATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(),
        SEQUERYAPI_GetList(_, 0, _, _))
        .Times(1)
        .WillOnce(DoAll(
            SaveArgPointee<0>(&captured_param),
            Return((STATUS)SESTATUS_ERROR)));

    (void)ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_RECENT_WATCHED, &count, lcn_list);

    EXPECT_EQ(captured_param.list_type,  RECENT_WATCHED_CHANNEL);
    EXPECT_EQ(captured_param.sort_type,  SE_LIST_SORT_TYPE_TIME);
    EXPECT_EQ(captured_param.sort_order, DESCENDING);
    EXPECT_EQ(captured_param.filter,     NON_RADIO_CHANNELS);
}

/**
 * @Test Case Number: 13
 * @brief Verify that list_user_id in SE_LIST_PARAM matches the value
 *        returned by SECONFIGAPI_GetConfigParam for SE_CFG_USER_ID.
 * @details PopulateSEListParamFromChannelType writes the active user ID
 *          retrieved from SECONFIGAPI_GetConfigParam into
 *          se_list_param.list_user_id. The captured SE_LIST_PARAM passed
 *          to SEQUERYAPI_GetList must reflect that value (7 in this test).
 * @param[in]  list_type = SE_CHANNEL_LIST_TYPE_MOST_WATCHED
 *             *count    = 5
 *             lcn_list  = valid buffer
 * @return ERROR (SESTATUS_ERROR used to isolate user_id verification)
 *         SE_LIST_PARAM.list_user_id == 7
 */
TEST_F(AppEngineStateEngineInitTest,
       GetChannelLcnList_UserIdPropagatedToListParam_TestPositive)
{
    USHORT        count = 5;
    USHORT        lcn_list[5] = {0};
    SE_LIST_PARAM captured_param;
    const SEUBYTE test_user_id = 7;

    memset(&captured_param, 0, sizeof(captured_param));

    EXPECT_CALL(GetInstance<AppEngine_stateengineinitMock>(),
        SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID, _))
        .Times(1)
        .WillOnce(DoAll(
            Invoke([test_user_id](SE_CFG_TYPE, void *param) {
                *(SEUBYTE *)param = test_user_id;
            }),
            Return(SESTATUS_OK)));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(),
        SEQUERYAPI_GetList(_, 0, _, _))
        .Times(1)
        .WillOnce(DoAll(
            SaveArgPointee<0>(&captured_param),
            Return((STATUS)SESTATUS_ERROR)));

    (void)ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_MOST_WATCHED, &count, lcn_list);

    EXPECT_EQ(captured_param.list_user_id, test_user_id);
}

/**
 * @Test Case Number: 14
 * @brief Verify that a successful SEQUERYAPI_GetList returning num_items == 0
 *        still returns OK with *count set to 0.
 * @details SESTATUS_OK from SEQUERYAPI_GetList unconditionally means
 *          success; the function sets *count = num_items (0 here) and
 *          returns OK, regardless of whether any items were found.
 * @param[in]  list_type = SE_CHANNEL_LIST_TYPE_MOST_WATCHED
 *             *count    = 5
 *             lcn_list  = valid buffer
 * @return OK; *count == 0
 */
TEST_F(AppEngineStateEngineInitTest,
       GetChannelLcnList_QueryApiReturnsZeroItems_TestPositive)
{
    USHORT count = 5;
    USHORT lcn_list[5] = {0};

    EXPECT_CALL(GetInstance<AppEngine_stateengineinitMock>(),
        SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID, _))
        .Times(1)
        .WillOnce(Return(SESTATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(),
        SEQUERYAPI_GetList(_, 0, _, _))
        .Times(1)
        .WillOnce(DoAll(
            SetArgPointee<2>((USHORT)0),
            Return((STATUS)SESTATUS_OK)));

    STATUS result = ENGAPIStatisticsEngineGetChannelLcnList(
        SE_CHANNEL_LIST_TYPE_MOST_WATCHED, &count, lcn_list);

    EXPECT_EQ(result, OK);
    EXPECT_EQ(count, (USHORT)0);
}
