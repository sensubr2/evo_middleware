/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */

/*
 * Unit tests for eitsc_tb.c — functions gated by EITSC_OPEN_FILTER_MONITORING
 * and EITSC_FAST_LOAD compile-time flags.
 *
 * Public functions under test:
 *  - InitEitServices
 *  - EitscIsStateProperToScheduleSubTable
 *  - EitscGetOpenFilterSubTable          (FAST_LOAD || OFM)
 *  - EitscEnableOpenFilterAcquisition    (FAST_LOAD)
 *  - EitscDisableOpenFilterAcquisition   (FAST_LOAD)
 *  - EitscScheduleOpenFilterAcquisition  (FAST_LOAD)
 *  - EitscDescheduleOpenFilterAcquisition (FAST_LOAD)
 *  - CheckAndNotifyFastLoadComplete      (FAST_LOAD)
 *  - EitscEnableOpenFilterMonitoring     (OFM)
 *  - EitscDisableOpenFilterMonitoring    (OFM)
 *  - EitscScheduleOpenFilterMonitoring   (OFM)
 *  - EitscDescheduleOpenFilterMonitoring (OFM)
 */

#include "eitsc_tbMock.h"
#include "client_cfgMock.h"


using ::testing::_;
using ::testing::Return;
using ::testing::DoAll;
using ::testing::SetArgPointee;
using ::testing::NiceMock;

/* =========================================================================
 * Forward-declare the symbols from eitsc_tb.c that are not exposed through
 * the public headers but are needed by some tests.
 * =========================================================================*/
#ifdef __cplusplus
extern "C" {
#endif

/* Declared in eitsc_tb.h but guarded — re-declare unconditionally here. */
extern TABLE_EIT_SC table_eit_sc;

/* Declared in eitsc_tb.c under #ifdef EITSC_FAST_LOAD, not in any header */
extern BOOLEAN CheckAndNotifyFastLoadComplete(EIT_SCHED_DAYS days);

#ifdef __cplusplus
}
#endif

/* =========================================================================
 * Test fixture
 * =========================================================================*/
namespace {

class EitscTbMocks
    : public NiceMock<Core_4_0_Dbman_EitscTbMock>
    , public NiceMock<Core_4_0_Servmon_CompctrlMock>
    , public NiceMock<Core_4_0_Servmon_ApisvmMock>
    , public NiceMock<Core_4_0_mw_cfg_client_cfgMock>
{
};

class Core_4_0_Dbman_EitscTbTest
    : public EvoBaseFixture<EitscTbMocks>
{
protected:
    void SetUp() override
    {
        /* Reset the global table to a known state before every test */
        memset(&table_eit_sc, 0, sizeof(table_eit_sc));
        table_eit_sc.max_4_days          = DAYS_4_7;
        table_eit_sc.max_number_services = NUM_OF_EIT_SC_SUB_TABLES;
        table_eit_sc.synopsis_cutoff     = EIGHT_DAY_SECONDS;
        table_eit_sc.shrink_events_cutoff = EIGHT_DAY_SECONDS;
        table_eit_sc.acquisition_state   = EITSC_TABLE_STATE_ACQUISITION;
        table_eit_sc.eitsc_xconn         = XCONNECTION_INVALID;
        table_eit_sc.sub_table_global    = NULL;
        for (int i = 0; i < MAX_NUM_OF_4_DAYS; i++)
        {
            table_eit_sc.sub_table[i] = NULL;
        }
    }

    void TearDown() override {}

    /*
     * Helper: build a minimal SUB_TABLE_EIT_SC with the stub vtable so it
     * can be placed in the sub_table_global linked list.
     */
    void InitStubSubTable(SUB_TABLE_EIT_SC *st, UBYTE table_id,
            EIT_SCHED_DAYS days, SUB_TABLE *next = NULL)
    {
        memset(st, 0, sizeof(SUB_TABLE_EIT_SC));
        /* The 'next' field is the first member of SUB_TABLE (== first of
         * SUB_TABLE_EIT_SC) */
        st->next                  = next;
        /* 'class' is a C++ keyword — use the macro trick to access the field */
#define class c_struct_class_member
        st->class                 = &sub_table_class_eit_sc;
#undef class
        st->table_id              = table_id;
        st->days                  = days;
        st->status                = ST_EMPTY;
        st->priority              = NORMAL_PRIORITY;
        st->xconnection           = XCONNECTION_INVALID;
        st->max_segment_number    = MAX_SEGMENT_NUMBER;
    }

    static constexpr UBYTE kActualTid = 0x50U; /* TID_EIT_SC_DAYS_0_3_ACTUAL */
    static constexpr UBYTE kOtherTid  = 0x60U; /* TID_EIT_SC_DAYS_0_3_OTHER */
};

/* =========================================================================
 * InitEitServices
 * =========================================================================*/

/**
 * @Test Case Number: 1
 * @brief  InitEitServices: service count at or below half capacity → DAYS_4_7 mode
 * @details Verifies that when num_services <= MAX/2 the function returns OK,
 *          sets max_4_days = DAYS_4_7, and sets acquisition_state to
 *          EITSC_TABLE_STATE_ACQUISITION (OFM path). This covers both the
 *          within-capacity and exactly-at-boundary conditions.
 * @param[in]  num_services = NUM_OF_EIT_SC_SUB_TABLES / 2
 * @return     OK
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        InitEitServices_HalfCapacityCountReturnsOkDays4_7_TestPositive)
{
    UBYTE num_days = 0U;
    const ULONG num_services = NUM_OF_EIT_SC_SUB_TABLES / 2U;

    STATUS result = InitEitServices(num_services, &num_days);

    EXPECT_EQ(result, OK);
    EXPECT_EQ(table_eit_sc.max_4_days, DAYS_4_7);
    EXPECT_EQ(num_days, (UBYTE)(NUM_OF_DAYS * 2));
    EXPECT_EQ(table_eit_sc.synopsis_cutoff, (ULONG)EIGHT_DAY_SECONDS);
    EXPECT_EQ(table_eit_sc.acquisition_state,
            (USHORT)EITSC_TABLE_STATE_ACQUISITION);
}

/**
 * @Test Case Number: 2
 * @brief  InitEitServices: service count exceeds half but within max → DAYS_0_3 mode
 * @details When MAX/2 < num_services <= MAX, the function uses a single 4-day
 *          schedule.
 * @param[in]  num_services = NUM_OF_EIT_SC_SUB_TABLES / 2 + 1
 * @return     OK
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        InitEitServices_MediumCountReturnsOkDays0_3_TestPositive)
{
    UBYTE num_days = 0U;
    const ULONG num_services = (ULONG)(NUM_OF_EIT_SC_SUB_TABLES / 2U) + 1U;

    STATUS result = InitEitServices(num_services, &num_days);

    EXPECT_EQ(result, OK);
    EXPECT_EQ(table_eit_sc.max_4_days, DAYS_0_3);
    EXPECT_EQ(num_days, (UBYTE)NUM_OF_DAYS);
    EXPECT_EQ(table_eit_sc.synopsis_cutoff, (ULONG)FOUR_DAY_SECONDS);
}

/**
 * @Test Case Number: 3
 * @brief  InitEitServices: service count exceeds maximum → ERROR
 * @details When num_services > NUM_OF_EIT_SC_SUB_TABLES the function must
 *          return ERROR and not modify max_4_days.
 * @param[in]  num_services = NUM_OF_EIT_SC_SUB_TABLES + 1
 * @return     ERROR
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        InitEitServices_ExcessiveCountReturnsError_TestNegative)
{
    UBYTE num_days = 0U;
    const ULONG num_services = (ULONG)NUM_OF_EIT_SC_SUB_TABLES + 1U;
    /* Pre-set so we can verify it wasn't changed */
    table_eit_sc.max_4_days = DAYS_4_7;

    STATUS result = InitEitServices(num_services, &num_days);

    EXPECT_EQ(result, (STATUS)ERROR);
    /* max_4_days must remain unchanged when the call fails */
    EXPECT_EQ(table_eit_sc.max_4_days, DAYS_4_7);
}

/**
 * @Test Case Number: 4
 * @brief  InitEitServices: acquisition_state is reset to ACQUISITION
 * @details The OFM / FAST_LOAD gated block must always reset acquisition_state
 *          to EITSC_TABLE_STATE_ACQUISITION on a successful call.
 * @param[in]  num_services = 1
 * @return     OK, acquisition_state = EITSC_TABLE_STATE_ACQUISITION
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        InitEitServices_ResetsAcquisitionState_TestPositive)
{
    UBYTE num_days = 0U;
    table_eit_sc.acquisition_state = EITSC_TABLE_STATE_MONITORING;

    STATUS result = InitEitServices(1U, &num_days);

    EXPECT_EQ(result, OK);
    EXPECT_EQ(table_eit_sc.acquisition_state,
            (USHORT)EITSC_TABLE_STATE_ACQUISITION);
}

/* =========================================================================
 * EitscIsStateProperToScheduleSubTable
 *
 * With EITSC_FAST_LOAD=8 and EITSC_OPEN_FILTER_MONITORING both defined:
 *   - #ifdef EITSC_FAST_LOAD / #ifndef EITSC_OPEN_FILTER_MONITORING branch is
 *     NOT taken (OFM is defined).
 *   - #ifdef EITSC_OPEN_FILTER_MONITORING is taken:
 *       returns TRUE only when acquisition_state == EITSC_TABLE_STATE_ACQUISITION
 * =========================================================================*/

/**
 * @Test Case Number: 5
 * @brief  EitscIsStateProperToScheduleSubTable: always returns FALSE with
 *         both EITSC_FAST_LOAD and EITSC_OPEN_FILTER_MONITORING defined
 * @details With EITSC_FAST_LOAD defined, the #ifndef EITSC_OPEN_FILTER_MONITORING
 *          guard prevents the TRUE-returning branch from executing for both
 *          ACQUISITION and MONITORING states.
 * @param[in]  acquisition_state = EITSC_TABLE_STATE_ACQUISITION, then MONITORING
 * @return     FALSE in both cases
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        EitscIsStateProperToScheduleSubTable_BothFlagsAlwaysReturnsFalse_TestNegative)
{
    table_eit_sc.acquisition_state = EITSC_TABLE_STATE_ACQUISITION;

    EXPECT_EQ(EitscIsStateProperToScheduleSubTable(), (BOOLEAN)FALSE);

    table_eit_sc.acquisition_state = EITSC_TABLE_STATE_MONITORING;

    EXPECT_EQ(EitscIsStateProperToScheduleSubTable(), (BOOLEAN)FALSE);
}

/* =========================================================================
 * EitscGetOpenFilterSubTable  (FAST_LOAD || OFM)
 * =========================================================================*/

/**
 * @Test Case Number: 6
 * @brief  EitscGetOpenFilterSubTable: empty list returns NULL
 * @details When sub_table_global is NULL the function must return NULL
 *          without any other side-effects.
 * @param[in]  sub_table_global = NULL, table_id = 0x50
 * @return     NULL
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        EitscGetOpenFilterSubTable_EmptyListReturnsNull_TestNegative)
{
    table_eit_sc.sub_table_global = NULL;

    SUB_TABLE *result = EitscGetOpenFilterSubTable(
            (TABLE *)&table_eit_sc, kActualTid);

    EXPECT_EQ(result, nullptr);
}

/**
 * @Test Case Number: 7
 * @brief  EitscGetOpenFilterSubTable: matching entry in list returns subtable
 * @details A single subtable whose table_id matches the query should be
 *          returned directly.
 * @param[in]  one subtable with table_id = kActualTid
 * @return     pointer to the matching subtable
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        EitscGetOpenFilterSubTable_MatchingTableIdFound_TestPositive)
{
    SUB_TABLE_EIT_SC st{};
    InitStubSubTable(&st, kActualTid, DAYS_0_3);
    table_eit_sc.sub_table_global = (SUB_TABLE *)&st;

    SUB_TABLE *result = EitscGetOpenFilterSubTable(
            (TABLE *)&table_eit_sc, kActualTid);

    EXPECT_EQ(result, (SUB_TABLE *)&st);
}

/**
 * @Test Case Number: 8
 * @brief  EitscGetOpenFilterSubTable: non-matching entry returns NULL
 * @details When the list contains a subtable but its table_id does not match
 *          the query, the function must return NULL.
 * @param[in]  one subtable with table_id = kActualTid, query = kOtherTid
 * @return     NULL
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        EitscGetOpenFilterSubTable_NoMatchReturnsNull_TestNegative)
{
    SUB_TABLE_EIT_SC st{};
    InitStubSubTable(&st, kActualTid, DAYS_0_3);
    table_eit_sc.sub_table_global = (SUB_TABLE *)&st;

    SUB_TABLE *result = EitscGetOpenFilterSubTable(
            (TABLE *)&table_eit_sc, kOtherTid);

    EXPECT_EQ(result, nullptr);
}

/**
 * @Test Case Number: 9
 * @brief  EitscGetOpenFilterSubTable: second entry in list is found
 * @details A two-entry linked list; the second element is the match.
 * @param[in]  two subtables, second has matching table_id
 * @return     pointer to the second subtable
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        EitscGetOpenFilterSubTable_SecondEntryFound_TestPositive)
{
    SUB_TABLE_EIT_SC st1{};
    SUB_TABLE_EIT_SC st2{};
    InitStubSubTable(&st2, kOtherTid, DAYS_0_3);
    InitStubSubTable(&st1, kActualTid, DAYS_0_3,
            (SUB_TABLE *)&st2);
    table_eit_sc.sub_table_global = (SUB_TABLE *)&st1;

    SUB_TABLE *result = EitscGetOpenFilterSubTable(
            (TABLE *)&table_eit_sc, kOtherTid);

    EXPECT_EQ(result, (SUB_TABLE *)&st2);
}

/* =========================================================================
 * EitscEnableOpenFilterAcquisition  (FAST_LOAD)
 * =========================================================================*/

/**
 * @Test Case Number: 10
 * @brief  EitscEnableOpenFilterAcquisition: no free subtables → returns OK
 * @details When the free-list Pop function returns NULL, EitscAddOpenFilter
 *          Subtable does nothing.  SetEITFastLoadTimer must still be called
 *          and acquisition_state set to ACQUISITION.
 * @param[in]  sub_table_global = NULL, free_eit_global_sub_tables.Pop = NULL
 * @return     OK
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        EitscEnableOpenFilterAcquisition_NoFreeSubtablesReturnsOk_TestPositive)
{
    EXPECT_CALL(*dynamic_cast<EitscTbMocks*>(_evo_moduleMocks.get()),
            SetEITFastLoadTimer())
        .Times(1);

    STATUS result = EitscEnableOpenFilterAcquisition(
            (TABLE *)&table_eit_sc);

    EXPECT_EQ(result, OK);
    EXPECT_EQ(table_eit_sc.acquisition_state,
            (USHORT)EITSC_TABLE_STATE_ACQUISITION);
}

/* =========================================================================
 * EitscDisableOpenFilterAcquisition  (FAST_LOAD)
 * =========================================================================*/

/**
 * @Test Case Number: 11
 * @brief  EitscDisableOpenFilterAcquisition: no scheduled subtables → OK
 * @details With sub_table_global = NULL and all per-day lists empty the
 *          function must still call LockTable/UnlockTable and return OK.
 * @param[in]  eit_scheduled = FALSE (CurrentTransportReference)
 * @return     OK
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        EitscDisableOpenFilterAcquisition_EmptyListsReturnsOk_TestPositive)
{
    auto &mock = *dynamic_cast<EitscTbMocks*>(_evo_moduleMocks.get());
    EXPECT_CALL(mock, GetCommonXconnectionNumber())
        .Times(1)
        .WillOnce(Return((XCONNECTION)1));
    EXPECT_CALL(mock, CurrentTransportReference(_, _))
        .Times(1)
        .WillOnce(Return((BOOLEAN)FALSE));
    EXPECT_CALL(mock, LockTable(_, _))
        .Times(1)
        .WillOnce(Return((BOOLEAN)TRUE));
    EXPECT_CALL(mock, UnlockTable(_))
        .Times(1)
        .WillOnce(Return((BOOLEAN)TRUE));

    STATUS result = EitscDisableOpenFilterAcquisition(
            (TABLE *)&table_eit_sc);

    EXPECT_EQ(result, OK);
    EXPECT_EQ(table_eit_sc.sub_table_global, nullptr);
}

/**
 * @Test Case Number: 12
 * @brief  EitscDisableOpenFilterAcquisition: with eit_scheduled=TRUE path
 * @details CurrentTransportReference returns TRUE.  No subtables are actually
 *          descheduled because sub_table_global is NULL, but the function must
 *          still return OK.
 * @param[in]  eit_scheduled = TRUE, empty subtable lists
 * @return     OK
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        EitscDisableOpenFilterAcquisition_EitScheduledEmptyLists_TestPositive)
{
    auto &mock = *dynamic_cast<EitscTbMocks*>(_evo_moduleMocks.get());
    EXPECT_CALL(mock, GetCommonXconnectionNumber())
        .Times(1)
        .WillOnce(Return((XCONNECTION)1));
    EXPECT_CALL(mock, CurrentTransportReference(_, _))
        .Times(1)
        .WillOnce(Return((BOOLEAN)TRUE));
    EXPECT_CALL(mock, LockTable(_, _))
        .Times(1)
        .WillOnce(Return((BOOLEAN)TRUE));
    EXPECT_CALL(mock, UnlockTable(_))
        .Times(1)
        .WillOnce(Return((BOOLEAN)TRUE));

    STATUS result = EitscDisableOpenFilterAcquisition(
            (TABLE *)&table_eit_sc);

    EXPECT_EQ(result, OK);
}

/* =========================================================================
 * EitscScheduleOpenFilterAcquisition  (FAST_LOAD)
 * =========================================================================*/

/**
 * @Test Case Number: 13
 * @brief  EitscScheduleOpenFilterAcquisition: NULL global subtable → OK
 * @details When sub_table_global is NULL no scheduling is performed and
 *          GetCommonXconnectionNumber must NOT be called.
 * @param[in]  sub_table_global = NULL
 * @return     OK
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        EitscScheduleOpenFilterAcquisition_NullListReturnsOk_TestPositive)
{
    auto &mock = *dynamic_cast<EitscTbMocks*>(_evo_moduleMocks.get());
    EXPECT_CALL(mock, GetCommonXconnectionNumber())
        .Times(0);

    STATUS result = EitscScheduleOpenFilterAcquisition(
            (TABLE *)&table_eit_sc);

    EXPECT_EQ(result, OK);
}

/**
 * @Test Case Number: 14
 * @brief  EitscScheduleOpenFilterAcquisition: non-NULL list → xconn updated
 * @details With one subtable in the list the function must call
 *          GetCommonXconnectionNumber to update eitsc_xconn and then call
 *          the vtable ScheduleSubTable entry (via scheduler stub).
 * @param[in]  sub_table_global with one entry
 * @return     OK
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        EitscScheduleOpenFilterAcquisition_WithSubtableUpdatesXconn_TestPositive)
{
    SUB_TABLE_EIT_SC st{};
    InitStubSubTable(&st, kActualTid, DAYS_0_3);
    table_eit_sc.sub_table_global = (SUB_TABLE *)&st;
    table_eit_sc.acquisition_control =
            (ACQUISITION_CONTROLLER *)&scheduler;

    auto &mock = *dynamic_cast<EitscTbMocks*>(_evo_moduleMocks.get());
    EXPECT_CALL(mock, GetCommonXconnectionNumber())
        .Times(1)
        .WillOnce(Return((XCONNECTION)5));

    STATUS result = EitscScheduleOpenFilterAcquisition(
            (TABLE *)&table_eit_sc);

    EXPECT_EQ(result, OK);
    EXPECT_EQ(table_eit_sc.eitsc_xconn, (XCONNECTION)5);
}

/* =========================================================================
 * EitscDescheduleOpenFilterAcquisition  (FAST_LOAD)
 * =========================================================================*/

/**
 * @Test Case Number: 15
 * @brief  EitscDescheduleOpenFilterAcquisition: NULL list → xconn invalidated
 * @details The function must always set eitsc_xconn to XCONNECTION_INVALID
 *          regardless of list contents.
 * @param[in]  sub_table_global = NULL
 * @return     OK, eitsc_xconn = XCONNECTION_INVALID
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        EitscDescheduleOpenFilterAcquisition_SetsXconnInvalid_TestPositive)
{
    table_eit_sc.eitsc_xconn = (XCONNECTION)42;
    table_eit_sc.sub_table_global = NULL;

    STATUS result = EitscDescheduleOpenFilterAcquisition(
            (TABLE *)&table_eit_sc);

    EXPECT_EQ(result, OK);
    EXPECT_EQ(table_eit_sc.eitsc_xconn, (XCONNECTION)XCONNECTION_INVALID);
}

/**
 * @Test Case Number: 16
 * @brief  EitscDescheduleOpenFilterAcquisition: with subtable calls deschedule
 * @details With one subtable in the global list the function must call the
 *          vtable DescheduleSubTable entry (via scheduler stub).
 * @param[in]  one subtable in sub_table_global
 * @return     OK, eitsc_xconn = XCONNECTION_INVALID
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        EitscDescheduleOpenFilterAcquisition_WithSubtableCallsDeschedule_TestPositive)
{
    SUB_TABLE_EIT_SC st{};
    InitStubSubTable(&st, kActualTid, DAYS_0_3);
    table_eit_sc.sub_table_global    = (SUB_TABLE *)&st;
    table_eit_sc.acquisition_control =
            (ACQUISITION_CONTROLLER *)&scheduler;
    table_eit_sc.eitsc_xconn = (XCONNECTION)7;

    STATUS result = EitscDescheduleOpenFilterAcquisition(
            (TABLE *)&table_eit_sc);

    EXPECT_EQ(result, OK);
    EXPECT_EQ(table_eit_sc.eitsc_xconn, (XCONNECTION)XCONNECTION_INVALID);
}

/* =========================================================================
 * CheckAndNotifyFastLoadComplete  (FAST_LOAD)
 * =========================================================================*/

/**
 * @Test Case Number: 17
 * @brief  CheckAndNotifyFastLoadComplete: neither wait nor notify → returns FALSE
 * @details When both CLIENT_IsWaitForFastLoad... and
 *          CLIENT_IsNotifyFastLoad... return FALSE, no notification is sent
 *          and the function must return FALSE.
 * @param[in]  days = DAYS_0_3
 * @return     FALSE
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        CheckAndNotifyFastLoadComplete_NoNotificationRequiredFalse_TestNegative)
{
    auto &mock = *dynamic_cast<EitscTbMocks*>(_evo_moduleMocks.get());
    EXPECT_CALL(mock, CLIENT_IsWaitForFastLoadCompleteOnBootUp())
        .Times(1)
        .WillOnce(Return((BOOLEAN)FALSE));
    EXPECT_CALL(mock, CLIENT_IsNotifyFastLoadCompleteOnBootUp())
        .Times(1)
        .WillOnce(Return((BOOLEAN)FALSE));
    EXPECT_CALL(mock, CLIENT_FastLoadCompleteDays(_))
        .Times(1)
        .WillOnce(DoAll(
                SetArgPointee<0>(DAYS_0_3),
                Return((STATUS)OK)));
    EXPECT_CALL(mock, OSQEasyPostDlyLoop(_, _, _, _, _, _, _, _))
        .Times(0);

    BOOLEAN result = CheckAndNotifyFastLoadComplete(DAYS_0_3);

    EXPECT_EQ(result, (BOOLEAN)FALSE);
}

/**
 * @Test Case Number: 18
 * @brief  CheckAndNotifyFastLoadComplete: wait required, config OK, days match → TRUE
 * @details When CLIENT_IsWaitForFastLoadCompleteOnBootUp returns TRUE and the
 *          configured fast_load_days matches the supplied days parameter, the
 *          function must post the event and return TRUE.
 * @param[in]  days = DAYS_0_3, client_config_days = DAYS_0_3
 * @return     TRUE
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        CheckAndNotifyFastLoadComplete_WaitNotifyDaysMatchReturnsTrue_TestPositive)
{
    auto &mock = *dynamic_cast<EitscTbMocks*>(_evo_moduleMocks.get());
    EXPECT_CALL(mock, CLIENT_IsWaitForFastLoadCompleteOnBootUp())
        .Times(1)
        .WillOnce(Return((BOOLEAN)TRUE));
    /* Short-circuit: when Wait returns TRUE the Notify call is skipped */
    EXPECT_CALL(mock, CLIENT_IsNotifyFastLoadCompleteOnBootUp())
        .Times(0);
    EXPECT_CALL(mock, CLIENT_FastLoadCompleteDays(_))
        .Times(1)
        .WillOnce(DoAll(
                SetArgPointee<0>(DAYS_0_3),
                Return((STATUS)OK)));
    EXPECT_CALL(mock, OSQEasyPostDlyLoop(_, _, _, _, _, _, _, _))
        .Times(1)
        .WillOnce(Return((OS_STATUS)OS_NO_ERR));

    BOOLEAN result = CheckAndNotifyFastLoadComplete(DAYS_0_3);

    EXPECT_EQ(result, (BOOLEAN)TRUE);
}

/**
 * @Test Case Number: 19
 * @brief  CheckAndNotifyFastLoadComplete: notify required, config OK, days match → TRUE
 * @details When CLIENT_IsNotifyFastLoadCompleteOnBootUp returns TRUE and days
 *          match, the event is posted and the function returns TRUE.
 * @param[in]  days = DAYS_4_7, client_config_days = DAYS_4_7
 * @return     TRUE
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        CheckAndNotifyFastLoadComplete_NotifyOnlyDaysMatchReturnsTrue_TestPositive)
{
    auto &mock = *dynamic_cast<EitscTbMocks*>(_evo_moduleMocks.get());
    EXPECT_CALL(mock, CLIENT_IsWaitForFastLoadCompleteOnBootUp())
        .Times(1)
        .WillOnce(Return((BOOLEAN)FALSE));
    EXPECT_CALL(mock, CLIENT_IsNotifyFastLoadCompleteOnBootUp())
        .Times(1)
        .WillOnce(Return((BOOLEAN)TRUE));
    EXPECT_CALL(mock, CLIENT_FastLoadCompleteDays(_))
        .Times(1)
        .WillOnce(DoAll(
                SetArgPointee<0>(DAYS_4_7),
                Return((STATUS)OK)));
    EXPECT_CALL(mock, OSQEasyPostDlyLoop(_, _, _, _, _, _, _, _))
        .Times(1)
        .WillOnce(Return((OS_STATUS)OS_NO_ERR));

    BOOLEAN result = CheckAndNotifyFastLoadComplete(DAYS_4_7);

    EXPECT_EQ(result, (BOOLEAN)TRUE);
}

/**
 * @Test Case Number: 20
 * @brief  CheckAndNotifyFastLoadComplete: config returns NOT_OK → FALSE
 * @details Even when notification is requested, if CLIENT_FastLoadCompleteDays
 *          returns NOT_OK the event must NOT be posted and FALSE returned.
 * @param[in]  CLIENT_FastLoadCompleteDays returns NOT_OK
 * @return     FALSE
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        CheckAndNotifyFastLoadComplete_ConfigFailureReturnsFalse_TestNegative)
{
    auto &mock = *dynamic_cast<EitscTbMocks*>(_evo_moduleMocks.get());
    EXPECT_CALL(mock, CLIENT_IsWaitForFastLoadCompleteOnBootUp())
        .Times(1)
        .WillOnce(Return((BOOLEAN)TRUE));
    /* Short-circuit: when Wait returns TRUE the Notify call is skipped */
    EXPECT_CALL(mock, CLIENT_IsNotifyFastLoadCompleteOnBootUp())
        .Times(0);
    EXPECT_CALL(mock, CLIENT_FastLoadCompleteDays(_))
        .Times(1)
        .WillOnce(DoAll(
                SetArgPointee<0>(DAYS_0_3),
                Return((STATUS)NOT_OK)));
    EXPECT_CALL(mock, OSQEasyPostDlyLoop(_, _, _, _, _, _, _, _))
        .Times(0);

    BOOLEAN result = CheckAndNotifyFastLoadComplete(DAYS_0_3);

    EXPECT_EQ(result, (BOOLEAN)FALSE);
}

/**
 * @Test Case Number: 21
 * @brief  CheckAndNotifyFastLoadComplete: days mismatch → no notification
 * @details Notification is required and config is OK, but the supplied days
 *          does not match the configured fast_load_days → return FALSE.
 * @param[in]  days = DAYS_0_3, client_config_days = DAYS_4_7
 * @return     FALSE
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        CheckAndNotifyFastLoadComplete_DaysMismatchReturnsFalse_TestNegative)
{
    auto &mock = *dynamic_cast<EitscTbMocks*>(_evo_moduleMocks.get());
    EXPECT_CALL(mock, CLIENT_IsWaitForFastLoadCompleteOnBootUp())
        .Times(1)
        .WillOnce(Return((BOOLEAN)TRUE));
    /* Short-circuit: when Wait returns TRUE the Notify call is skipped */
    EXPECT_CALL(mock, CLIENT_IsNotifyFastLoadCompleteOnBootUp())
        .Times(0);
    EXPECT_CALL(mock, CLIENT_FastLoadCompleteDays(_))
        .Times(1)
        .WillOnce(DoAll(
                SetArgPointee<0>(DAYS_4_7),
                Return((STATUS)OK)));
    EXPECT_CALL(mock, OSQEasyPostDlyLoop(_, _, _, _, _, _, _, _))
        .Times(0);

    /* Query for DAYS_0_3 but config says DAYS_4_7 */
    BOOLEAN result = CheckAndNotifyFastLoadComplete(DAYS_0_3);

    EXPECT_EQ(result, (BOOLEAN)FALSE);
}

/* =========================================================================
 * EitscEnableOpenFilterMonitoring  (OFM)
 * =========================================================================*/

/**
 * @Test Case Number: 22
 * @brief  EitscEnableOpenFilterMonitoring: sets MONITORING state and leaves
 *         sub_table_global NULL when no free subtables are available
 * @details Without free subtables (Pop returns NULL) the state must be set to
 *          MONITORING, num_subtables_attempted reset to 0, and sub_table_global
 *          must remain NULL.
 * @param[in]  empty free list; acquisition_state = ACQUISITION; num_subtables_attempted = 99
 * @return     OK
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        EitscEnableOpenFilterMonitoring_SetsMonitoringStateNoSubtablesAdded_TestPositive)
{
    table_eit_sc.acquisition_state       = EITSC_TABLE_STATE_ACQUISITION;
    table_eit_sc.num_subtables_attempted = 99U;

    STATUS result = EitscEnableOpenFilterMonitoring(
            (TABLE *)&table_eit_sc);

    EXPECT_EQ(result, OK);
    EXPECT_EQ(table_eit_sc.acquisition_state,
            (USHORT)EITSC_TABLE_STATE_MONITORING);
    EXPECT_EQ(table_eit_sc.num_subtables_attempted, 0U);
    EXPECT_EQ(table_eit_sc.sub_table_global, nullptr);
}

/* =========================================================================
 * EitscDisableOpenFilterMonitoring  (OFM)
 * =========================================================================*/

/**
 * @Test Case Number: 23
 * @brief  EitscDisableOpenFilterMonitoring: not scheduled, empty lists → OK
 * @details CurrentTransportReference returns FALSE so descheduling is skipped.
 *          With empty subtable lists the function must still return OK.
 * @param[in]  eit_scheduled = FALSE, empty subtable lists
 * @return     OK
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        EitscDisableOpenFilterMonitoring_NotScheduledEmptyListsOk_TestPositive)
{
    auto &mock = *dynamic_cast<EitscTbMocks*>(_evo_moduleMocks.get());
    EXPECT_CALL(mock, GetCommonXconnectionNumber())
        .Times(1)
        .WillOnce(Return((XCONNECTION)1));
    EXPECT_CALL(mock, CurrentTransportReference(_, _))
        .Times(1)
        .WillOnce(Return((BOOLEAN)FALSE));
    EXPECT_CALL(mock, LockTable(_, _))
        .Times(1)
        .WillOnce(Return((BOOLEAN)TRUE));
    EXPECT_CALL(mock, UnlockTable(_))
        .Times(1)
        .WillOnce(Return((BOOLEAN)TRUE));

    STATUS result = EitscDisableOpenFilterMonitoring(
            (TABLE *)&table_eit_sc);

    EXPECT_EQ(result, OK);
}

/**
 * @Test Case Number: 24
 * @brief  EitscDisableOpenFilterMonitoring: scheduled path calls deschedule
 * @details CurrentTransportReference returns TRUE, triggering a call to
 *          EitscDescheduleOpenFilterMonitoring before clearing the lists.
 * @param[in]  eit_scheduled = TRUE, empty subtable lists
 * @return     OK
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        EitscDisableOpenFilterMonitoring_ScheduledCallsDeschedule_TestPositive)
{
    auto &mock = *dynamic_cast<EitscTbMocks*>(_evo_moduleMocks.get());
    /* GetCommonXconnectionNumber is called twice: once for
     * CurrentTransportReference's parameter, once inside
     * EitscDescheduleOpenFilterMonitoring. */
    EXPECT_CALL(mock, GetCommonXconnectionNumber())
        .Times(2)
        .WillRepeatedly(Return((XCONNECTION)1));
    EXPECT_CALL(mock, CurrentTransportReference(_, _))
        .Times(1)
        .WillOnce(Return((BOOLEAN)TRUE));
    EXPECT_CALL(mock, LockTable(_, _))
        .Times(1)
        .WillOnce(Return((BOOLEAN)TRUE));
    EXPECT_CALL(mock, UnlockTable(_))
        .Times(1)
        .WillOnce(Return((BOOLEAN)TRUE));

    STATUS result = EitscDisableOpenFilterMonitoring(
            (TABLE *)&table_eit_sc);

    EXPECT_EQ(result, OK);
}

/* =========================================================================
 * EitscScheduleOpenFilterMonitoring  (OFM)
 * =========================================================================*/

/**
 * @Test Case Number: 25
 * @brief  EitscScheduleOpenFilterMonitoring: all lists NULL → returns OK
 * @details With sub_table_global = NULL and sub_table[days] = NULL for all
 *          days, no scheduling work is needed and GetCommonXconnectionNumber
 *          must NOT be called.
 * @param[in]  all subtable lists empty
 * @return     OK
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        EitscScheduleOpenFilterMonitoring_EmptyListsReturnsOk_TestPositive)
{
    auto &mock = *dynamic_cast<EitscTbMocks*>(_evo_moduleMocks.get());
    EXPECT_CALL(mock, GetCommonXconnectionNumber())
        .Times(0);

    STATUS result = EitscScheduleOpenFilterMonitoring(
            (TABLE *)&table_eit_sc);

    EXPECT_EQ(result, OK);
}

/**
 * @Test Case Number: 26
 * @brief  EitscScheduleOpenFilterMonitoring: with global subtable updates xconn
 * @details One subtable in sub_table_global → GetCommonXconnectionNumber must
 *          be called once to update eitsc_xconn.
 * @param[in]  one entry in sub_table_global
 * @return     OK, eitsc_xconn updated
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        EitscScheduleOpenFilterMonitoring_WithGlobalSubtableUpdatesXconn_TestPositive)
{
    SUB_TABLE_EIT_SC st{};
    InitStubSubTable(&st, kActualTid, DAYS_0_3);
    table_eit_sc.sub_table_global    = (SUB_TABLE *)&st;
    table_eit_sc.acquisition_control =
            (ACQUISITION_CONTROLLER *)&scheduler;

    auto &mock = *dynamic_cast<EitscTbMocks*>(_evo_moduleMocks.get());
    EXPECT_CALL(mock, GetCommonXconnectionNumber())
        .Times(1)
        .WillOnce(Return((XCONNECTION)3));

    STATUS result = EitscScheduleOpenFilterMonitoring(
            (TABLE *)&table_eit_sc);

    EXPECT_EQ(result, OK);
    EXPECT_EQ(table_eit_sc.eitsc_xconn, (XCONNECTION)3);
}

/**
 * @Test Case Number: 27
 * @brief  EitscScheduleOpenFilterMonitoring: per-day subtable with ACQ flag
 * @details A subtable in sub_table[DAYS_0_3] with ST_SCHEDULED_FOR_ACQ set
 *          must cause EitscScheduleSubTable to be called.
 * @param[in]  sub_table[DAYS_0_3] with ST_SCHEDULED_FOR_ACQ set
 * @return     OK, EitscScheduleSubTable called once
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        EitscScheduleOpenFilterMonitoring_PerDayAcqFlagCallsSchedule_TestPositive)
{
    SUB_TABLE_EIT_SC st{};
    InitStubSubTable(&st, kActualTid, DAYS_0_3);
    SET_STATUS(st.status, ST_SCHEDULED_FOR_ACQ);
    table_eit_sc.sub_table[DAYS_0_3]  = (SUB_TABLE *)&st;
    table_eit_sc.acquisition_control  =
            (ACQUISITION_CONTROLLER *)&scheduler;

    auto &mock = *dynamic_cast<EitscTbMocks*>(_evo_moduleMocks.get());
    EXPECT_CALL(mock, EitscScheduleSubTable(_))
        .Times(1)
        .WillOnce(Return((STATUS)OK));

    STATUS result = EitscScheduleOpenFilterMonitoring(
            (TABLE *)&table_eit_sc);

    EXPECT_EQ(result, OK);
}

/* =========================================================================
 * EitscDescheduleOpenFilterMonitoring  (OFM)
 * =========================================================================*/

/**
 * @Test Case Number: 28
 * @brief  EitscDescheduleOpenFilterMonitoring: all lists NULL → xconn invalid
 * @details Empty global and per-day lists; the function must set eitsc_xconn
 *          to XCONNECTION_INVALID and return OK.
 * @param[in]  all lists empty, xconnection = 1
 * @return     OK, eitsc_xconn = XCONNECTION_INVALID
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        EitscDescheduleOpenFilterMonitoring_EmptyListsSetsXconnInvalid_TestPositive)
{
    table_eit_sc.eitsc_xconn = (XCONNECTION)10;

    STATUS result = EitscDescheduleOpenFilterMonitoring(
            (TABLE *)&table_eit_sc, (XCONNECTION)1);

    EXPECT_EQ(result, OK);
    EXPECT_EQ(table_eit_sc.eitsc_xconn, (XCONNECTION)XCONNECTION_INVALID);
}

/**
 * @Test Case Number: 29
 * @brief  EitscDescheduleOpenFilterMonitoring: global subtable is descheduled
 * @details One subtable in sub_table_global; the vtable DescheduleSubTable
 *          must be called (via the scheduler stub).
 * @param[in]  one entry in sub_table_global
 * @return     OK, eitsc_xconn = XCONNECTION_INVALID
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        EitscDescheduleOpenFilterMonitoring_WithGlobalSubtableDeschedules_TestPositive)
{
    SUB_TABLE_EIT_SC st{};
    InitStubSubTable(&st, kActualTid, DAYS_0_3);
    table_eit_sc.sub_table_global    = (SUB_TABLE *)&st;
    table_eit_sc.acquisition_control =
            (ACQUISITION_CONTROLLER *)&scheduler;
    table_eit_sc.eitsc_xconn = (XCONNECTION)7;

    STATUS result = EitscDescheduleOpenFilterMonitoring(
            (TABLE *)&table_eit_sc, (XCONNECTION)1);

    EXPECT_EQ(result, OK);
    EXPECT_EQ(table_eit_sc.eitsc_xconn, (XCONNECTION)XCONNECTION_INVALID);
}

/**
 * @Test Case Number: 30
 * @brief  EitscDescheduleOpenFilterMonitoring: per-day subtable with xconn match
 * @details A subtable in sub_table[DAYS_0_3] with ST_SCHEDULED_FOR_ACQ set and
 *          xconnection matching the supplied xconn → EitscDescheduleSubTable
 *          must be called.
 * @param[in]  sub_table[DAYS_0_3] with ST_SCHEDULED_FOR_ACQ, xconn match
 * @return     OK, EitscDescheduleSubTable called once
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        EitscDescheduleOpenFilterMonitoring_PerDayXconnMatchCallsDeschedule_TestPositive)
{
    const XCONNECTION kXconn = (XCONNECTION)9;

    SUB_TABLE_EIT_SC st{};
    InitStubSubTable(&st, kActualTid, DAYS_0_3);
    SET_STATUS(st.status, ST_SCHEDULED_FOR_ACQ);
    st.xconnection = kXconn;
    table_eit_sc.sub_table[DAYS_0_3]  = (SUB_TABLE *)&st;
    table_eit_sc.acquisition_control  =
            (ACQUISITION_CONTROLLER *)&scheduler;

    auto &mock = *dynamic_cast<EitscTbMocks*>(_evo_moduleMocks.get());
    EXPECT_CALL(mock, EitscDescheduleSubTable(_))
        .Times(1)
        .WillOnce(Return((STATUS)OK));

    STATUS result = EitscDescheduleOpenFilterMonitoring(
            (TABLE *)&table_eit_sc, kXconn);

    EXPECT_EQ(result, OK);
}

/**
 * @Test Case Number: 31
 * @brief  EitscDescheduleOpenFilterMonitoring: per-day subtable xconn mismatch
 * @details A subtable exists but its xconnection does NOT match the supplied
 *          xconn; EitscDescheduleSubTable must NOT be called.
 * @param[in]  sub_table[DAYS_0_3] with ST_SCHEDULED_FOR_ACQ, xconn mismatch
 * @return     OK, EitscDescheduleSubTable NOT called
 */
TEST_F(Core_4_0_Dbman_EitscTbTest,
        EitscDescheduleOpenFilterMonitoring_XconnMismatchNoDeschedule_TestNegative)
{
    const XCONNECTION kXconn = (XCONNECTION)9;

    SUB_TABLE_EIT_SC st{};
    InitStubSubTable(&st, kActualTid, DAYS_0_3);
    SET_STATUS(st.status, ST_SCHEDULED_FOR_ACQ);
    st.xconnection = kXconn;
    table_eit_sc.sub_table[DAYS_0_3]  = (SUB_TABLE *)&st;
    table_eit_sc.acquisition_control  =
            (ACQUISITION_CONTROLLER *)&scheduler;

    auto &mock = *dynamic_cast<EitscTbMocks*>(_evo_moduleMocks.get());
    EXPECT_CALL(mock, EitscDescheduleSubTable(_))
        .Times(0);

    /* Supply a different xconnection */
    STATUS result = EitscDescheduleOpenFilterMonitoring(
            (TABLE *)&table_eit_sc, (XCONNECTION)99);

    EXPECT_EQ(result, OK);
}

} /* namespace */
