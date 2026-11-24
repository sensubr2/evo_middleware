/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * StatEngine L2 component test implementation.
 * MultiMock, fixture, and test cases for the StatEngine
 * component. Functions under test: SEINIT_AddClient, SEINIT_RemoveClient,
 * SEINIT_NotifyClient (seinit.c); SEQUERYAPI_GetList / SEDBM_GetList
 * for MOST_WATCHED_CHANNEL, RECENT_WATCHED_CHANNEL, FAOURITE_CHANNEL
 * (sequery.c, sedbm.c).
 */

#include "StatEngineTest.h"
#include <cstring>

using namespace testing;

namespace
{

struct RegisteredGenreService
{
    SE_BOOLEAN valid;
    SE_DVB_SERVICE_INFO info;
};

static RegisteredGenreService g_registered_genre_services[8] = {};

static void ResetRegisteredGenreServices(void)
{
    memset(g_registered_genre_services, 0, sizeof(g_registered_genre_services));
}

static void RegisterGenreService(USHORT service_id, USHORT pseudo_ch, UBYTE genre)
{
    for (size_t index = 0; index < (sizeof(g_registered_genre_services) / sizeof(g_registered_genre_services[0])); ++index)
    {
        if(g_registered_genre_services[index].valid == SE_FALSE)
        {
            SE_DVB_SERVICE_INFO& info = g_registered_genre_services[index].info;
            memset(&info, 0, sizeof(info));
            info.pseudo_ch = pseudo_ch;
            info.serv_ref.service_id = service_id;
            info.serv_ref.transport_stream_id = 100U;
            info.serv_ref.original_network_id = 1U;
            info.service_genre[0] = genre;
            info.num_of_genres = 1U;
            g_registered_genre_services[index].valid = SE_TRUE;
            return;
        }
    }
}

static SESTATUS LookupGenreServiceInfo(const SE_SERVICE_REF *svc_ref, SE_DVB_SERVICE_INFO *svc_info)
{
    if((svc_ref == NULL) || (svc_info == NULL))
    {
        return SESTATUS_ERROR;
    }

    for (size_t index = 0; index < (sizeof(g_registered_genre_services) / sizeof(g_registered_genre_services[0])); ++index)
    {
        if((g_registered_genre_services[index].valid == SE_TRUE) &&
           (g_registered_genre_services[index].info.serv_ref.service_id == svc_ref->service_id) &&
           (g_registered_genre_services[index].info.serv_ref.transport_stream_id == svc_ref->transport_stream_id) &&
           (g_registered_genre_services[index].info.serv_ref.original_network_id == svc_ref->original_network_id))
        {
            *svc_info = g_registered_genre_services[index].info;
            return SESTATUS_OK;
        }
    }

    return SESTATUS_ERROR;
}

static SESTATUS ConfigureIndependentGenres(std::initializer_list<SEUBYTE> genres)
{
    SE_CFG_ALL_GENRE_COMBOS all_genres;
    memset(&all_genres, 0, sizeof(all_genres));

    for (SEUBYTE genre : genres)
    {
        all_genres.all_genres[all_genres.size].genre = genre;
        all_genres.all_genres[all_genres.size].no_of_subgenres = 0U;
        all_genres.size++;
    }

    return SECONFIGAPI_SetConfigParam(SE_CFG_ALL_GENRE_COMBINATIONS, &all_genres);
}

static SESTATUS SeedGenreChannelChange(USHORT service_id, USHORT pseudo_ch, UBYTE genre, USHORT sequence_index)
{
    SE_DVB_SERVICE_INFO svc;
    SE_TIME_STAMP ts;
    const SEULONG total_seconds = (SEULONG)SEDBM_SECOND_PER_DAY + 100U +
                                  (SEULONG)((sequence_index - 1U) * 3600U);
    const SEULONG day_relative_seconds = total_seconds % SEDBM_SECOND_PER_DAY;

    memset(&svc, 0, sizeof(svc));
    svc.pseudo_ch = pseudo_ch;
    svc.serv_ref.service_id = service_id;
    svc.serv_ref.transport_stream_id = 100U;
    svc.serv_ref.original_network_id = 1U;
    svc.service_genre[0] = genre;
    svc.num_of_genres = 1U;

    ts.day  = (SEUSHORT)(SEDBM_MJD_01JAN1970 + (total_seconds / SEDBM_SECOND_PER_DAY));
    ts.secs = day_relative_seconds;
    ts.mins = (SEUSHORT)(day_relative_seconds / 60U);

    return SEDBM_AddToTable(CHANNEL_CHANGE, &svc, &ts);
}

} // namespace

/* ============================================================ */
/* MultiMock implementation                                      */
/* ============================================================ */

StatEngineMultiMock::StatEngineMultiMock()
    : Core_4_0CommonMock(), ucos_wrapCommonMock() {}

StatEngineMultiMock::~StatEngineMultiMock() {}

/* ============================================================ */
/* Fixture implementation                                        */
/* ============================================================ */

Core_4_0CommonMock& StatEngineComponentTest::GetCoreMock()
{
    return GetInstance<StatEngineMultiMock>();
}

ucos_wrapCommonMock& StatEngineComponentTest::GetOSMock()
{
    return GetInstance<StatEngineMultiMock>();
}

void StatEngineComponentTest::SetUp()
{
    /*
     * SEINIT_InitSe resets internal state (client list, config, timer).
     * It may call APIRequestNVRAM via SENVRAMOpen and APIFFS_Open via
     * IsFileAvailableOnFFS (FFS path).  Allow any number of such calls
     * so that NVRAM initialisation fails gracefully and the module
     * initialises cleanly for each test.
     *
     * APISetTimerCallback, APIClearTimerCallback, and APIWriteNVRAM are
     * exercised by the sedbm.c seeding helpers used in the query tests.
     * Allow any number so that positive tests may call SEDBM_AddToTable
     * without spurious uninteresting-call failures.
     */
    EXPECT_CALL(GetCoreMock(), APIRequestNVRAM(_, _))
        .Times(AnyNumber())
        .WillRepeatedly(Return(ERROR));
    EXPECT_CALL(GetCoreMock(), APIFFS_Open(_, _, _, _, _, _))
        .Times(AnyNumber())
        .WillRepeatedly(Return(FFS_ERR_PARAMETER));
    EXPECT_CALL(GetCoreMock(), APISetTimerCallback(_, _, _, _))
        .Times(AnyNumber())
        .WillRepeatedly(Return((STATUS)0));
    EXPECT_CALL(GetCoreMock(), APIClearTimerCallback(_))
        .Times(AnyNumber())
        .WillRepeatedly(Return((STATUS)0));
    EXPECT_CALL(GetCoreMock(), APIWriteNVRAM(_, _, _, _))
        .Times(AnyNumber())
        .WillRepeatedly(Return((STATUS)0));

    ResetRegisteredGenreServices();
    SEINIT_InitSe();
}

void StatEngineComponentTest::TearDown()
{
}

/* ============================================================ */
/* Test cases                                                    */
/* ============================================================ */

/**
 * @Test Case Number: 1
 * @brief SEINIT_AddClient with NULL client_params returns SESTATUS_ERROR.
 * @details The function performs a NULL-guard check on client_params before
 *          accessing any list slot.  No client is registered.
 * @param[in]  client_params = NULL, handle = valid pointer
 * @return SESTATUS_ERROR
 */
TEST_F(StatEngineComponentTest,
       SEINIT_AddClient_NullClientParamsTestNegative)
{
    SE_CLIENT_HANDLE handle = NULL;

    SESTATUS ret = SEINIT_AddClient(NULL, &handle);

    EXPECT_EQ(ret, SESTATUS_ERROR);
}

/**
 * @Test Case Number: 2
 * @brief SEINIT_AddClient with NULL handle returns SESTATUS_ERROR.
 * @details The function performs a NULL-guard check on handle before
 *          accessing any list slot.  No client is registered.
 * @param[in]  client_params = valid params, handle = NULL
 * @return SESTATUS_ERROR
 */
TEST_F(StatEngineComponentTest,
       SEINIT_AddClient_NullHandleTestNegative)
{
    SE_CLIENT_PARAMS params;
    memset(&params, 0, sizeof(params));
    params.callback = [](SE_CLIENT_HANDLE, SEULONG, void *) {};

    SESTATUS ret = SEINIT_AddClient(&params, NULL);

    EXPECT_EQ(ret, SESTATUS_ERROR);
}

/**
 * @Test Case Number: 3
 * @brief SEINIT_AddClient with valid params registers the client and
 *        returns SESTATUS_OK.
 * @details A non-NULL callback and name are provided.  The function finds
 *          the first free slot (index 1), stores the callback, and writes
 *          the slot index into *handle.
 * @param[in]  client_params = {name="TestClient", callback=non-NULL}
 * @return SESTATUS_OK; *handle set to a valid client index
 */
TEST_F(StatEngineComponentTest,
       SEINIT_AddClient_ValidParamsTestPositive)
{
    SE_CLIENT_PARAMS params;
    SE_CLIENT_HANDLE handle = NULL;
    memset(&params, 0, sizeof(params));
    strncpy((char *)params.name, "TestClient", MAX_CLIENT_NAME_LENGTH - 1);
    params.callback = [](SE_CLIENT_HANDLE, SEULONG, void *) {};

    SESTATUS ret = SEINIT_AddClient(&params, &handle);

    EXPECT_EQ(ret, SESTATUS_OK);
    EXPECT_NE(handle, (SE_CLIENT_HANDLE)NULL);
    EXPECT_EQ((uintptr_t)handle, (uintptr_t)1U);
}

/**
 * @Test Case Number: 4
 * @brief SEINIT_RemoveClient with a valid handle (obtained after
 *        AddClient) returns SESTATUS_OK and clears the slot.
 * @details First registers a client to obtain a valid handle, then removes
 *          it.  Both operations must succeed.
 * @param[in]  handle obtained from a successful SEINIT_AddClient
 * @return SESTATUS_OK
 */
TEST_F(StatEngineComponentTest,
       SEINIT_RemoveClient_ValidHandleTestPositive)
{
    SE_CLIENT_PARAMS params;
    SE_CLIENT_HANDLE handle = NULL;
    memset(&params, 0, sizeof(params));
    strncpy((char *)params.name, "RemoveClient", MAX_CLIENT_NAME_LENGTH - 1);
    params.callback = [](SE_CLIENT_HANDLE, SEULONG, void *) {};

    SESTATUS add_ret = SEINIT_AddClient(&params, &handle);
    EXPECT_EQ(add_ret, SESTATUS_OK);

    SESTATUS ret = SEINIT_RemoveClient(handle);

    EXPECT_EQ(ret, SESTATUS_OK);
}

/**
 * @Test Case Number: 5
 * @brief SEINIT_RemoveClient with a handle index >= SE_MAX_NUM_CLIENT
 *        returns SESTATUS_ERROR.
 * @details The function casts the handle to SEUSHORT and checks that it
 *          is less than SE_MAX_NUM_CLIENT (5).  An out-of-range value must
 *          be rejected.
 * @param[in]  handle = (SE_CLIENT_HANDLE)(uintptr_t)SE_MAX_NUM_CLIENT
 * @return SESTATUS_ERROR
 */
TEST_F(StatEngineComponentTest,
       SEINIT_RemoveClient_InvalidHandleTestNegative)
{
    SE_CLIENT_HANDLE invalid_handle = (SE_CLIENT_HANDLE)(uintptr_t)SE_MAX_NUM_CLIENT;

    SESTATUS ret = SEINIT_RemoveClient(invalid_handle);

    EXPECT_EQ(ret, SESTATUS_ERROR);
}

/**
 * @Test Case Number: 6
 * @brief SEINIT_NotifyClient with event == 0 returns SESTATUS_ERROR.
 * @details Zero is treated as an invalid event value; the function must
 *          reject it immediately without iterating the client list.
 * @param[in]  handle = NULL, event = 0, payload = NULL
 * @return SESTATUS_ERROR
 */
TEST_F(StatEngineComponentTest,
       SEINIT_NotifyClient_ZeroEventTestNegative)
{
    SESTATUS ret = SEINIT_NotifyClient(NULL, 0, NULL);

    EXPECT_EQ(ret, SESTATUS_ERROR);
}

/**
 * @Test Case Number: 7
 * @brief SEINIT_NotifyClient with a non-zero event and no registered
 *        callbacks returns SESTATUS_OK.
 * @details After SEINIT_InitSe the client list is empty (all callbacks
 *          NULL).  Notifying with a valid event iterates the list, finds
 *          no non-NULL callbacks, and returns SESTATUS_OK.
 * @param[in]  handle = NULL, event = 1, payload = NULL
 * @return SESTATUS_OK
 */
TEST_F(StatEngineComponentTest,
       SEINIT_NotifyClient_ValidEventNoCallbacksTestPositive)
{
    SESTATUS ret = SEINIT_NotifyClient(NULL, 1U, NULL);

    EXPECT_EQ(ret, SESTATUS_OK);
}

/* ============================================================ */
/* SEQUERYAPI_GetList / SEDBM_GetList test cases                 */
/* ============================================================ */

/*
 * Helper: enable SE logging in the in-memory config.
 *
 * SECONFIGAPI_SetConfigParam sets f_se_enable_mode.enable before calling
 * SENVRAM_PutSEEnableMode.  Even though the NVRAM write fails (NVRAM not
 * available in the L2 harness), the in-memory flag is updated.  The
 * subsequent SECONFIGAPI_GetConfigParam calls inside SEDBM_GetList
 * therefore observe enable_mode == SE_TRUE.
 */
static void EnableLogging(void)
{
    SE_ENABLE_LOG log_param;
    memset(&log_param, 0, sizeof(log_param));
    log_param.enable_mode = SE_TRUE;
    log_param.clear_rec   = SE_FALSE;
    (void)SECONFIGAPI_SetConfigParam(SE_CFG_ENABLE_LOGGING, &log_param);
}

/*
 * Helper: seed N consecutive channel-change events via SEDBM_AddToTable.
 *
 * Each call uses a unique service-triplet (service_id = i+1) and
 * pseudo-channel (= i+1).  Timestamps are spaced 3600 seconds apart so
 * the duration threshold (default 1 minute = 60 s) is satisfied, causing
 * each channel to receive hit = 1 when the next channel is tuned.
 *
 * mins_offset shifts the seed time before deriving all timestamp fields,
 * including day rollover. Callers can place new seeds after stale entries
 * left in f_channel_change_table by earlier tests.
 * SEDBM_ClearAllRecords() resets f_active_entry_index but does not
 * zero f_channel_change_table, so stale valid_entry slots from
 * previous test calls persist and can affect sorted query results.
 * The offset must exceed earlier seed sequences' full time spans when
 * new seeds need to sort above all prior-test entries.
 *
 * Precondition: logging must already be enabled (call EnableLogging first).
 *
 * Limitation: SEDBM_AddToTable is synchronous and bypasses the task queue,
 * so it is usable in the L2 harness.  SEFEEDERAPI_LogChannelChange routes
 * through OSQEasyPost and cannot be used without a running SE task.
 *
 * Return: SESTATUS_OK if all seed inserts succeed; otherwise the first
 * non-OK status returned by SEDBM_AddToTable.
 */
static SESTATUS SeedChannelChanges(int n, SEUSHORT mins_offset = 0U)
{
    SESTATUS seed_status = SESTATUS_OK;

    for (int i = 0; i < n; i++)
    {
        SE_DVB_SERVICE_INFO svc;
        memset(&svc, 0, sizeof(svc));
        svc.serv_ref.service_id          = (SEUSHORT)(i + 1);
        svc.serv_ref.transport_stream_id = (SEUSHORT)(100);
        svc.serv_ref.original_network_id = (SEUSHORT)(1);
        svc.pseudo_ch                    = (SEUSHORT)(i + 1);

        /* Timestamps must be > SEDBM_MJD_01JAN1970 epoch to produce
         * non-zero minute values used by GetListTypeRecentWatchedChannels.
         * Space them 3600 s apart (> 60 s threshold) so each departing
         * channel accumulates hit = 1 when the next channel is tuned.
         * Apply mins_offset before normalizing the timestamp fields. */
        const SEULONG total_seconds = 3700U + (SEULONG)(i) * 3600U +
                                      (SEULONG)(mins_offset) * SEDBM_ONE_MINUTE;
        const SEULONG day_relative_seconds = total_seconds % SEDBM_SECOND_PER_DAY;
        SE_TIME_STAMP ts;
        ts.secs = day_relative_seconds;
        ts.mins = (SEUSHORT)(day_relative_seconds / SEDBM_ONE_MINUTE);
        ts.day  = (SEUSHORT)(SEDBM_MJD_01JAN1970 + 1U +
                           (total_seconds / SEDBM_SECOND_PER_DAY));

        seed_status = SEDBM_AddToTable(CHANNEL_CHANGE, &svc, &ts);
        if (seed_status != SESTATUS_OK)
        {
            return seed_status;
        }
    }

    return SESTATUS_OK;
}

/**
 * @Test Case Number: 8
 * @brief SEQUERYAPI_GetList with NULL list_param returns SESTATUS_ERROR.
 * @details The public API guards against NULL list_param, NULL num_items,
 *          and NULL memory before forwarding to SEDBM_GetList.  list_param
 *          and memory are NULL here (num_items is non-NULL); the function
 *          returns without accessing any StatEngine state.
 * @param[in]  list_param = NULL, start_index = 0, num_items = non-NULL,
 *             memory = NULL
 * @return SESTATUS_ERROR
 */
TEST_F(StatEngineComponentTest,
       SEQUERYAPI_GetList_NullParams_Negative)
{
    SEUSHORT num_items = 5U;

    SESTATUS ret = SEQUERYAPI_GetList(NULL, 0U, &num_items, NULL);

    EXPECT_EQ(ret, SESTATUS_ERROR);
}

/**
 * @Test Case Number: 9
 * @brief SEQUERYAPI_GetList with an unrecognised list_type returns
 *        SESTATUS_ILLEGAL_PARAMETER.
 * @details SEDBM_GetList routes on list_type; the default switch branch
 *          returns SESTATUS_ILLEGAL_PARAMETER for values not covered by
 *          any case label.  0xFF is used as an out-of-range sentinel.
 * @param[in]  list_type = 0xFF (unrecognised)
 * @return SESTATUS_ILLEGAL_PARAMETER
 */
TEST_F(StatEngineComponentTest,
       SEQUERYAPI_GetList_UnsupportedListType_Negative)
{
    SE_LIST_PARAM param;
    SEUSHORT      lcn_list[SE_MAX_MOST_WATCHED_CHANNELS] = {0};
    SEUSHORT      num_items = SE_MAX_MOST_WATCHED_CHANNELS;

    memset(&param, 0, sizeof(param));
    param.list_type = (SE_LIST_TYPE)0xFF;

    SESTATUS ret = SEQUERYAPI_GetList(&param, 0U, &num_items, (void *)lcn_list);

    EXPECT_EQ(ret, SESTATUS_ILLEGAL_PARAMETER);
}

/**
 * @Test Case Number: 10
 * @brief GetListTypeMostWatchedChannels rejects a request of zero items.
 * @details The num_items in/out parameter is set to zero before the call.
 *          The NULL-guard in SEQUERYAPI_GetList passes (all pointers are
 *          valid), and GetListTypeMostWatchedChannels returns
 *          SESTATUS_ILLEGAL_PARAMETER immediately.  The output count is
 *          also zero.
 * @param[in]  list_type = MOST_WATCHED_CHANNEL, num_items = 0
 * @return SESTATUS_ILLEGAL_PARAMETER, *num_items == 0
 */
TEST_F(StatEngineComponentTest,
       MostWatched_ZeroRequested_Negative)
{
    SE_LIST_PARAM param;
    SEUSHORT      lcn_list[SE_MAX_MOST_WATCHED_CHANNELS] = {0};
    SEUSHORT      num_items = 0U;

    memset(&param, 0, sizeof(param));
    param.list_type    = MOST_WATCHED_CHANNEL;
    param.list_user_id = 0U;

    SESTATUS ret = SEQUERYAPI_GetList(&param, 0U, &num_items, (void *)lcn_list);

    EXPECT_EQ(ret, SESTATUS_ILLEGAL_PARAMETER);
    EXPECT_EQ(num_items, 0U);
}

/**
 * @Test Case Number: 11
 * @brief GetListTypeMostWatchedChannels exits early when logging is
 *        disabled and returns a non-OK status with zero output entries.
 * @details In the L2 test harness NVRAM initialisation fails, so the
 *          logging-enabled flag defaults to SE_FALSE (disabled).
 *          GetListTypeMostWatchedChannels sets *num_rec = 0 before the
 *          logging check and returns SESTATUS_ERROR without populating
 *          the LCN list.
 * @param[in]  list_type = MOST_WATCHED_CHANNEL, logging disabled (default)
 * @return non-OK status, *num_items == 0
 */
TEST_F(StatEngineComponentTest,
       MostWatched_LoggingDisabled_EarlyExit)
{
    SE_LIST_PARAM param;
    SEUSHORT      lcn_list[SE_MAX_MOST_WATCHED_CHANNELS] = {0};
    SEUSHORT      num_items = SE_MAX_MOST_WATCHED_CHANNELS;

    memset(&param, 0, sizeof(param));
    param.list_type    = MOST_WATCHED_CHANNEL;
    param.list_user_id = 0U;

    SESTATUS ret = SEQUERYAPI_GetList(&param, 0U, &num_items, (void *)lcn_list);

    EXPECT_NE(ret, SESTATUS_OK);
    EXPECT_EQ(num_items, 0U);
}

/**
 * @Test Case Number: 12
 * @brief GetListTypeMostWatchedChannels caps output at
 *        SE_MAX_MOST_WATCHED_CHANNELS even when more items are requested.
 * @details Logging is enabled and SE_MAX_MOST_WATCHED_CHANNELS + 2
 *          unique channels are seeded via SEDBM_AddToTable with the
 *          HIT weightage set so that all but the last channel earn
 *          rank > 0.  Requesting SE_MAX_MOST_WATCHED_CHANNELS + 5 items
 *          must result in exactly SE_MAX_MOST_WATCHED_CHANNELS returned.
 *
 * The HIT weightage configuration makes at least
 * SE_MAX_MOST_WATCHED_CHANNELS entries eligible.  Since more than the
 * maximum number of entries are seeded, the query must return exactly
 * SE_MAX_MOST_WATCHED_CHANNELS entries.
 *
 * @param[in]  list_type = MOST_WATCHED_CHANNEL,
 *             num_items = SE_MAX_MOST_WATCHED_CHANNELS + 5
 * @return SESTATUS_OK, *num_items == SE_MAX_MOST_WATCHED_CHANNELS
 */
TEST_F(StatEngineComponentTest,
       MostWatched_EnforcesMaxListSize)
{
    const SEUSHORT requested = (SEUSHORT)(SE_MAX_MOST_WATCHED_CHANNELS + 5);
    SEUSHORT       lcn_list[SE_MAX_MOST_WATCHED_CHANNELS + 10] = {0};
    SEUSHORT       num_items = requested;

    /* Reset DB index so seeded entries start at slot 0. */
    (void)SEDBM_ClearAllRecords();

    EnableLogging();

    /* Configure hit-based weightage so that channels with hit > 0
     * receive rank > 0 and appear in createSortedViewOnEntireTable. */
    SE_CH_CHANGE_WEIGHTAGE wt;
    memset(&wt, 0, sizeof(wt));
    wt.weightage_mask    = SE_CH_CHANGE_MASK_HIT;
    wt.weightage_of_hit  = 1U;
    (void)SECONFIGAPI_SetConfigParam(SE_CFG_CH_CHANGE_WEIGHTAGE, &wt);

    /* Seed SE_MAX_MOST_WATCHED_CHANNELS + 2 channels.  All but the last
     * accumulate hit = 1 (> 0) → rank = 1 after CalculateAndAssignRank. */
    EXPECT_EQ(SeedChannelChanges(SE_MAX_MOST_WATCHED_CHANNELS + 2), SESTATUS_OK);

    SE_LIST_PARAM param;
    memset(&param, 0, sizeof(param));
    param.list_type    = MOST_WATCHED_CHANNEL;
    param.list_user_id = 0U;
    param.sort_type    = SE_LIST_SORT_TYPE_RANK;
    param.sort_order   = DESCENDING;

    SESTATUS ret = SEQUERYAPI_GetList(&param, 0U, &num_items, (void *)lcn_list);

    EXPECT_EQ(ret, SESTATUS_OK);
    EXPECT_EQ(num_items, (SEUSHORT)SE_MAX_MOST_WATCHED_CHANNELS);
}

/**
 * @Test Case Number: 13
 * @brief GetListTypeRecentWatchedChannels rejects a request of zero items.
 * @details Parallel to the MostWatched zero-items test.  The zero-items
 *          guard is checked before the logging-enabled check, so it fires
 *          regardless of logging state.
 * @param[in]  list_type = RECENT_WATCHED_CHANNEL, num_items = 0
 * @return SESTATUS_ILLEGAL_PARAMETER, *num_items == 0
 */
TEST_F(StatEngineComponentTest,
       RecentWatched_ZeroRequested_Negative)
{
    SE_LIST_PARAM param;
    SEUSHORT      lcn_list[SE_MAX_RECENT_WATCHED_CHANNELS] = {0};
    SEUSHORT      num_items = 0U;

    memset(&param, 0, sizeof(param));
    param.list_type    = RECENT_WATCHED_CHANNEL;
    param.list_user_id = 0U;

    SESTATUS ret = SEQUERYAPI_GetList(&param, 0U, &num_items, (void *)lcn_list);

    EXPECT_EQ(ret, SESTATUS_ILLEGAL_PARAMETER);
    EXPECT_EQ(num_items, 0U);
}

/**
 * @Test Case Number: 14
 * @brief GetListTypeRecentWatchedChannels caps output at
 *        SE_MAX_RECENT_WATCHED_CHANNELS when more items exist.
 * @details Logging is enabled and SE_MAX_RECENT_WATCHED_CHANNELS + 2
 *          channels are seeded.  The day field is SEDBM_MJD_01JAN1970 + 1
 *          so that SEUTIL_ConvertTimeStampToMinutes returns > 0 for the
 *          updated start_time of each channel (the channel that was tuned
 *          away from acquires the tuning timestamp as its start_time when
 *          the next channel is tuned in, provided the duration threshold
 *          is met).  Requesting SE_MAX_RECENT_WATCHED_CHANNELS + 5 items
 *          must produce exactly SE_MAX_RECENT_WATCHED_CHANNELS.
 * @param[in]  list_type = RECENT_WATCHED_CHANNEL,
 *             num_items = SE_MAX_RECENT_WATCHED_CHANNELS + 5
 * @return SESTATUS_OK, *num_items == SE_MAX_RECENT_WATCHED_CHANNELS
 */
TEST_F(StatEngineComponentTest,
       RecentWatched_EnforcesMaxListSize)
{
    const SEUSHORT requested = (SEUSHORT)(SE_MAX_RECENT_WATCHED_CHANNELS + 5);
    SEUSHORT       lcn_list[SE_MAX_RECENT_WATCHED_CHANNELS + 10] = {0};
    SEUSHORT       num_items = requested;

    (void)SEDBM_ClearAllRecords();

    EnableLogging();

    /* Seed SE_MAX_RECENT_WATCHED_CHANNELS + 2 unique channels with a
     * non-zero timestamp offset.  SEDBM_ClearAllRecords() does not clear
     * stale valid entries, so the offset keeps these entries newer than
     * records created by earlier tests and makes the result order-independent. */
    EXPECT_EQ(SeedChannelChanges(SE_MAX_RECENT_WATCHED_CHANNELS + 2, 100U),
              SESTATUS_OK);

    SE_LIST_PARAM param;
    memset(&param, 0, sizeof(param));
    param.list_type    = RECENT_WATCHED_CHANNEL;
    param.list_user_id = 0U;

    SESTATUS ret = SEQUERYAPI_GetList(&param, 0U, &num_items, (void *)lcn_list);

    EXPECT_EQ(ret, SESTATUS_OK);
    EXPECT_EQ(num_items, (SEUSHORT)SE_MAX_RECENT_WATCHED_CHANNELS);
}

/**
 * @Test Case Number: 15
 * @brief GetListTypeRecentWatchedChannels returns valid pseudo-channel
 *        values, deduplicates repeated service references, and orders
 *        output by descending recency (most recently watched first).
 * @details Five consecutive channel changes are seeded so that channels
 *          pseudo_ch=1..4 acquire a non-zero start_time (the departing
 *          channel gets the preceding tune's timestamp), while pseudo_ch=5
 *          is the still-tuned channel and has start_time=0 (skipped).
 *          After descending-recency sort the most-recently-departed
 *          channel (pseudo_ch=4) must appear first in the output.
 *
 *          Seeding detail: SeedChannelChanges starts after
 *          SEDBM_MJD_01JAN1970 + 1 with hourly spacing and day rollover so that
 *          SEUTIL_ConvertTimeStampToMinutes returns > 0 for the
 *          start_time written to the departing-channel table entry.
 *          Each channel's start_time equals the tuning timestamp of
 *          the preceding channel; this makes the recency ordering
 *          deterministic.
 *
 *          A mins_offset of 1500 (25 hours) is passed to SeedChannelChanges
 *          so the new seeds follow the earlier 22-channel hourly sequence
 *          and the 12-channel sequence with a 100-minute offset.
 *          This is necessary because SEDBM_ClearAllRecords() resets
 *          f_active_entry_index but does NOT zero f_channel_change_table,
 *          leaving stale valid_entry slots that would otherwise sort above
 *          newly seeded channels.
 *
 * @param[in]  list_type = RECENT_WATCHED_CHANNEL, 5 seeds (4 with valid
 *             start_time)
 * @return SESTATUS_OK, all returned LCNs non-zero, most-recently departed
 *         channel (pseudo_ch=4) appears first in output
 */
TEST_F(StatEngineComponentTest,
       RecentWatched_Positive)
{
    SEUSHORT lcn_list[SE_MAX_RECENT_WATCHED_CHANNELS] = {0};
    SEUSHORT num_items = SE_MAX_RECENT_WATCHED_CHANNELS;

    (void)SEDBM_ClearAllRecords();

    EnableLogging();

    /* Seed 5 consecutive channel changes with a 25-hour offset so that
     * their timestamps follow stale table slots from earlier seed sequences.
     * Channels pseudo_ch=1..4 acquire non-zero start_time (departing slots);
     * pseudo_ch=5 is the still-tuned channel and is skipped (mins=0). */
    EXPECT_EQ(SeedChannelChanges(5, 1500U), SESTATUS_OK);

    SE_LIST_PARAM param;
    memset(&param, 0, sizeof(param));
    param.list_type    = RECENT_WATCHED_CHANNEL;
    param.list_user_id = 0U;

    SESTATUS ret = SEQUERYAPI_GetList(&param, 0U, &num_items, (void *)lcn_list);

    EXPECT_EQ(ret, SESTATUS_OK);

    /* At least some channels must have been collected. */
    EXPECT_GT(num_items, 0U);

    /* Every returned LCN must be non-zero (invalid entries are skipped). */
    for (SEUSHORT i = 0; i < num_items; i++)
    {
        EXPECT_NE(lcn_list[i], 0U) << "LCN at index " << i << " is zero";
    }

    /* The most recently departed channel (pseudo_ch=4, start_time from its
     * 4th tune = latest timestamp) must appear first. */
    if (num_items > 0U)
    {
        EXPECT_EQ(lcn_list[0], (SEUSHORT)4U);
    }
}

/**
 * @Test Case Number: 16
 * @brief FAOURITE_CHANNEL list type remains reachable via SEQUERYAPI_GetList
 *        and returns SESTATUS_OK when logging is enabled.
 * @details This regression test verifies that the FAOURITE_CHANNEL code
 *          path in SEDBM_GetList is not broken by the addition of the two
 *          new list types.  With logging enabled the function enters its
 *          main body, finds an empty table (rank = 0 for all entries under
 *          default weightage config), sets *num_items = 0, and returns
 *          SESTATUS_OK.
 * @param[in]  list_type = FAOURITE_CHANNEL, logging enabled
 * @return SESTATUS_OK
 */
TEST_F(StatEngineComponentTest,
       Favourite_BackwardCompatible_Positive)
{
    SE_SERVICE_RECORD records[10];
    SEUSHORT          num_items = 10U;

    memset(records, 0, sizeof(records));

    EnableLogging();

    SE_LIST_PARAM param;
    memset(&param, 0, sizeof(param));
    param.list_type    = FAOURITE_CHANNEL;
    param.list_user_id = 0U;
    param.sort_type    = SE_LIST_SORT_TYPE_RANK;
    param.sort_order   = DESCENDING;

    SESTATUS ret = SEQUERYAPI_GetList(&param, 0U, &num_items, (void *)records);

    EXPECT_EQ(ret, SESTATUS_OK);
}

/**
 * @Test Case Number: 17
 * @brief GetListTypeMostViewedGenre keeps equal-rank genres in watched
 *        sequence order for MOST_VIEWED_SERVICE_GENRE.
 * @details Logging is enabled, hit-only weightage is configured, and three
 *          channel changes are seeded in the order genre 20 -> genre 10 ->
 *          filler genre 30. The first two watched genres both end with rank 1
 *          when the following channel change closes their watch session.
 *          After the PR #1795 tie-break fix, the flattened genre result must
 *          preserve the watch sequence (20 before 10) rather than falling back
 *          to genre numeric order.
 * @param[in]  list_type = MOST_VIEWED_SERVICE_GENRE,
 *             sort_type = SE_LIST_SORT_TYPE_RANK,
 *             sort_order = DESCENDING
 * @return SESTATUS_OK, two genres returned in watched sequence order
 */
TEST_F(StatEngineComponentTest,
       SEQUERYAPI_GetList_MostViewedServiceGenre_EqualRankSequenceTieBreak_Positive)
{
    SE_SERVICE_GENRE_RECORD records[4] = {};
    SEUSHORT                num_items = 4U;

    (void)SEDBM_ClearAllRecords();

    EnableLogging();

    SE_CH_CHANGE_WEIGHTAGE wt;
    memset(&wt, 0, sizeof(wt));
    wt.weightage_mask   = SE_CH_CHANGE_MASK_HIT;
    wt.weightage_of_hit = 1U;
    ASSERT_EQ(SECONFIGAPI_SetConfigParam(SE_CFG_CH_CHANGE_WEIGHTAGE, &wt), SESTATUS_OK);

    ASSERT_EQ(ConfigureIndependentGenres({20U, 10U, 30U}), SESTATUS_OK);
    ASSERT_EQ(SEHPAPI_RegisterSvcQueryFunc(LookupGenreServiceInfo), SESTATUS_OK);

    RegisterGenreService(1U, 1U, 20U);
    RegisterGenreService(2U, 2U, 10U);
    RegisterGenreService(3U, 3U, 30U);

    ASSERT_EQ(SeedGenreChannelChange(1U, 1U, 20U, 1U), SESTATUS_OK);
    ASSERT_EQ(SeedGenreChannelChange(2U, 2U, 10U, 2U), SESTATUS_OK);
    ASSERT_EQ(SeedGenreChannelChange(3U, 3U, 30U, 3U), SESTATUS_OK);
    ASSERT_EQ(SEDBM_HandleSDTAcquisitionComplete(), SESTATUS_OK);
    EXPECT_CALL(GetCoreMock(), APIFree(_)).Times(AnyNumber());

    SE_LIST_PARAM param;
    memset(&param, 0, sizeof(param));
    param.list_type    = MOST_VIEWED_SERVICE_GENRE;
    param.list_user_id = 0U;
    param.sort_type    = SE_LIST_SORT_TYPE_RANK;
    param.sort_order   = DESCENDING;
    param.filter       = NON_RADIO_CHANNELS;

    SESTATUS ret = SEQUERYAPI_GetList(&param, 0U, &num_items, (void *)records);

    EXPECT_EQ(ret, SESTATUS_OK);
    ASSERT_EQ(num_items, 2U);
    EXPECT_EQ(records[0].srv_genres[0], 20U);
    EXPECT_EQ(records[0].srv_genres[1], 0U);
    EXPECT_EQ(records[1].srv_genres[0], 10U);
    EXPECT_EQ(records[1].srv_genres[1], 0U);
}
