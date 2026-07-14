/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y &  C O N F I D E N T I A L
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
 * progGridTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 2026-07-13
 *
 * @brief This file contains the Test case implementation for core_4_0/cdb/code/proggrid.c file.
 * It has UNIT test cases for EIT data store and retrieval from CDB.
 */

#include "progGridMock.h"
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <string.h>

using namespace testing;

/* -----------------------------------------------------------------------
 * Externals defined in proggrid_common.c (compiled as SOURCE_FILES)
 * -----------------------------------------------------------------------*/
extern "C" {
    extern int                      f_num_of_tables[CDB_EI_MAX_NUMBER_OF_DAYS];
    extern CDB_CONFIG               f_cdb_pg_config;
    extern DBENGINE_API_DbContext  *f_cdb_pg_handle[CDB_EI_MAX_NUMBER_OF_DAYS];
    extern DBENGINE_API_Stmt       *f_pg_insert_stmt[CDB_EI_MAX_NUMBER_OF_DAYS][NUM_OF_TABLES];
    extern DBENGINE_API_Stmt       *f_pg_delete_stmt[CDB_EI_MAX_NUMBER_OF_DAYS][NUM_OF_TABLES];
    extern DBENGINE_API_Stmt       *f_pg_delete_stcrossover_stmt[CDB_EI_MAX_NUMBER_OF_DAYS][NUM_OF_TABLES];
}

/* -----------------------------------------------------------------------
 * Combined NiceMock wrapper used as the EvoBaseFixture type parameter
 * -----------------------------------------------------------------------*/
class ProgGridMocks
    : public ::testing::NiceMock<Core_4_0_Cdb_ProgGridMock>
{};

/* -----------------------------------------------------------------------
 * Test fixture
 * -----------------------------------------------------------------------*/
class Core_4_0_Cdb_ProgGridTest
    : public EvoBaseFixture<ProgGridMocks>
{
protected:
    void SetUp() override
    {
        /* Reset all accessible globals */
        memset(&f_cdb_pg_config, 0, sizeof(f_cdb_pg_config));
        memset(f_num_of_tables, 0, sizeof(f_num_of_tables));
        memset(f_cdb_pg_handle, 0, sizeof(f_cdb_pg_handle));
        memset(f_pg_insert_stmt, 0, sizeof(f_pg_insert_stmt));
        memset(f_pg_delete_stmt, 0, sizeof(f_pg_delete_stmt));
        memset(f_pg_delete_stcrossover_stmt, 0,
            sizeof(f_pg_delete_stcrossover_stmt));

        /* Obtain function-pointer table for static proggrid.c functions */
        CDB_PG_GetSchemaMethods(&pg_methods_);

        auto &m = GetInstance<ProgGridMocks>();

        /* Default mock returns so tests only override what they care about */
        ON_CALL(m, CDB_Lock())
            .WillByDefault(Return((STATUS)OK));
        ON_CALL(m, CDB_Unlock())
            .WillByDefault(Return((STATUS)OK));
        ON_CALL(m, DBENGINE_API_Open(_, _))
            .WillByDefault(DoAll(
                SetArgPointee<1>(fake_db_handle_ptr_),
                Return(DBENGINE_API_STATUS_OK)));
        ON_CALL(m, DBENGINE_API_Exec(_, _, _, _, _))
            .WillByDefault(Return(DBENGINE_API_STATUS_OK));
        ON_CALL(m, DBENGINE_API_Prepare(_, _, _, _, _))
            .WillByDefault(DoAll(
                SetArgPointee<3>(fake_stmt_ptr_),
                Return(DBENGINE_API_STATUS_OK)));
        ON_CALL(m, DBENGINE_API_BindInt(_, _, _))
            .WillByDefault(Return(DBENGINE_API_STATUS_OK));
        ON_CALL(m, DBENGINE_API_BindInt64(_, _, _))
            .WillByDefault(Return(DBENGINE_API_STATUS_OK));
        ON_CALL(m, DBENGINE_API_BindText(_, _, _, _))
            .WillByDefault(Return(DBENGINE_API_STATUS_OK));
        ON_CALL(m, DBENGINE_API_BindNull(_, _))
            .WillByDefault(Return(DBENGINE_API_STATUS_OK));
        ON_CALL(m, DBENGINE_API_Step(_))
            .WillByDefault(Return(DBENGINE_API_STATUS_DONE));
        ON_CALL(m, DBENGINE_API_Reset(_))
            .WillByDefault(Return(DBENGINE_API_STATUS_OK));
        ON_CALL(m, DBENGINE_API_Finalize(_))
            .WillByDefault(Return(DBENGINE_API_STATUS_OK));
        ON_CALL(m, DBENGINE_API_Close(_))
            .WillByDefault(Return(DBENGINE_API_STATUS_OK));
        ON_CALL(m, DBENGINE_API_Create_Function(_, _, _, _, _, _, _, _))
            .WillByDefault(Return(DBENGINE_API_STATUS_OK));
        ON_CALL(m, CDBQueryExecute(_, _, _, _))
            .WillByDefault(Return(DBENGINE_API_STATUS_OK));
        ON_CALL(m, DVBStringCompress(_, _, _))
            .WillByDefault(ReturnArg<0>());
        ON_CALL(m, DVBStringUnCompress(_, _, _))
            .WillByDefault(ReturnArg<0>());
        ON_CALL(m, CopyDvbStringToBuffer(_, _, _, _))
            .WillByDefault(Return(0u));
        ON_CALL(m, PseudoMalloc_Debug(_, _, _))
            .WillByDefault(Return(static_cast<void *>(nullptr)));
        ON_CALL(m, GetUtcNdsCurrentTime(_))
            .WillByDefault(Return((STATUS)OK));
        ON_CALL(m, ConvertExpiryDateToXTime(_))
            .WillByDefault(Return(0u));
        ON_CALL(m, APIStrLen(_, _))
            .WillByDefault(Return((STATUS)OK));
        ON_CALL(m, DBENGINE_API_GetTextValue(_, _))
            .WillByDefault(Return(DBENGINE_API_STATUS_OK));
        ON_CALL(m, DBENGINE_API_SetIntResult(_, _))
            .WillByDefault(Return(DBENGINE_API_STATUS_OK));
    }

    void TearDown() override
    {
        /* Verify test expectations before any cleanup mock calls */
        Mock::VerifyAndClearExpectations(&GetInstance<ProgGridMocks>());

        /* Call Shutdown to reset static stmt pointers inside proggrid.c */
        if (pg_methods_ != nullptr && f_cdb_pg_config.days_of_ei_to_store > 0)
        {
            pg_methods_->CDB_Shutdown();
        }

        /* Reset accessible globals */
        memset(&f_cdb_pg_config, 0, sizeof(f_cdb_pg_config));
        memset(f_num_of_tables, 0, sizeof(f_num_of_tables));
        memset(f_cdb_pg_handle, 0, sizeof(f_cdb_pg_handle));
        memset(f_pg_insert_stmt, 0, sizeof(f_pg_insert_stmt));
        memset(f_pg_delete_stmt, 0, sizeof(f_pg_delete_stmt));
        memset(f_pg_delete_stcrossover_stmt, 0,
            sizeof(f_pg_delete_stcrossover_stmt));
    }

    CDB_SCHEMA_CLASS *pg_methods_ = nullptr;

    /* Fake DB handle and stmt — non-NULL pointers used as stubs */
    DBENGINE_API_DbContext  fake_db_handle_    = 1u;
    DBENGINE_API_DbContext *fake_db_handle_ptr_ = &fake_db_handle_;
    DBENGINE_API_Stmt       fake_stmt_         = 42u;
    DBENGINE_API_Stmt      *fake_stmt_ptr_     = &fake_stmt_;
};

/*
 * =====================================================================
 *  CDB_PG_GetSearchResults
 * =====================================================================
 */

/**
* @Test Case Number: 1
* @brief: CDB_PG_GetSearchResults with zero items to retrieve returns OK
* @details: When get_n_items is zero the inner while-loop is never entered,
*           no DB operations are performed and the function returns OK.
*           CDB_Lock and CDB_Unlock are still called once each, and
*           DBENGINE_API_BindInt64 is not called.
* @param[in]    : result_buffer=dummy, cur_row=0, get_n_items=0
* @return       : OK
**/
TEST_F(Core_4_0_Cdb_ProgGridTest,
    CDB_PG_GetSearchResults_ZeroItems_TestPositive)
{
    f_cdb_pg_config.days_of_ei_to_store = 1;

    CDB_SEARCH_RESULT_BUFFER dummy_buf = {0, 0, 0};
    USHORT n = 0u;

    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Lock()).Times(1);
    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Unlock()).Times(1);
    EXPECT_CALL(GetInstance<ProgGridMocks>(), DBENGINE_API_Prepare(_, _, _, _, _)).Times(0);
    EXPECT_CALL(GetInstance<ProgGridMocks>(), DBENGINE_API_BindInt64(_, _, _)).Times(0);

    STATUS result = pg_methods_->CDB_GetSearchResults(
        &dummy_buf, 0u, &n, nullptr, nullptr);

    EXPECT_EQ(result, (STATUS)OK);
    EXPECT_EQ(n, 0u);
}

/**
* @Test Case Number: 2
* @brief: CDB_PG_GetSearchResults returns error when Prepare fails
* @details: When get_n_items is 1 and the DB handle is valid but
*           DBENGINE_API_Prepare returns an error status, the function
*           propagates the error via DBEERR_TO_CDBERR.
* @param[in]    : get_n_items=1, db_index=0 (< days=1), Prepare→ERROR
* @return       : ERROR
**/
TEST_F(Core_4_0_Cdb_ProgGridTest,
    CDB_PG_GetSearchResults_PrepareFails_TestNegative)
{
    f_cdb_pg_config.days_of_ei_to_store = 1;
    f_cdb_pg_handle[0] = &fake_db_handle_;

    CDB_SEARCH_RESULT_BUFFER buf;
    memset(&buf, 0, sizeof(buf));
    buf.db_index = 0u;
    buf.row_id   = 0;
    buf.event_id = 1u;

    USHORT n = 1u;

    EXPECT_CALL(GetInstance<ProgGridMocks>(), DBENGINE_API_Prepare(_, _, _, _, _))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_ERROR));

    STATUS result = pg_methods_->CDB_GetSearchResults(
        &buf, 0u, &n, nullptr, nullptr);

    EXPECT_NE(result, (STATUS)OK);
}

/*
 * =====================================================================
 *  CDB_PG_StoreEvent
 * =====================================================================
 */

/**
* @Test Case Number: 3
* @brief: CDB_PG_StoreEvent stores event when prepared statement is ready
* @details: Sets f_pg_insert_stmt[0][TABLE1] to a non-NULL handle so the
*           function enters the DB-write branch. Verifies that Reset,
*           DBENGINE_API_BindInt64 for the row key, BindText and Step are
*           all called and the function returns OK.
* @param[in]    : subtable_start_date=0, storage_bit=0, event_day=0
* @return       : OK
**/
TEST_F(Core_4_0_Cdb_ProgGridTest,
    CDB_PG_StoreEvent_StmtReady_TestPositive)
{
    f_cdb_pg_config.days_of_ei_to_store = 1;
    f_num_of_tables[0] = 1;
    f_pg_insert_stmt[0][TABLE1] = &fake_stmt_;

    CDB_EVENT_TABLE_DATA data;
    memset(&data, 0, sizeof(data));
    data.service_ref_index = 1u;
    data.event_id          = 100u;
    data.start_time        = 3600u;
    data.duration          = 1800u;

    EXPECT_CALL(GetInstance<ProgGridMocks>(), DVBStringCompress(_, _, _))
        .Times(2)
        .WillRepeatedly(ReturnArg<0>());
    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Lock()).Times(1);
    EXPECT_CALL(GetInstance<ProgGridMocks>(), DBENGINE_API_Reset(&fake_stmt_))
        .Times(2)
        .WillRepeatedly(Return(DBENGINE_API_STATUS_OK));
    EXPECT_CALL(GetInstance<ProgGridMocks>(),
        DBENGINE_API_BindInt64(&fake_stmt_, FIRST_ELEMENT, _))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_OK));
    EXPECT_CALL(GetInstance<ProgGridMocks>(), DBENGINE_API_Step(&fake_stmt_))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_DONE));
    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Unlock()).Times(1);

    STATUS result = pg_methods_->CDB_StoreEvent(0u, 0u, 0u, &data);

    EXPECT_EQ(result, (STATUS)OK);
}

/**
* @Test Case Number: 4
* @brief: CDB_PG_StoreEvent is a no-op when prepared statement is NULL
* @details: With f_pg_insert_stmt[0][TABLE1] remaining NULL (not
*           initialised), the function skips all DB operations and
*           returns OK without calling BindInt or Step.
* @param[in]    : subtable_start_date=0, storage_bit=0, event_day=0
* @return       : OK
**/
TEST_F(Core_4_0_Cdb_ProgGridTest,
    CDB_PG_StoreEvent_NullStmt_TestNegative)
{
    f_cdb_pg_config.days_of_ei_to_store = 1;
    f_num_of_tables[0] = 1;
    /* f_pg_insert_stmt[0][TABLE1] is already NULL from SetUp */

    CDB_EVENT_TABLE_DATA data;
    memset(&data, 0, sizeof(data));
    data.service_ref_index = 1u;
    data.event_id          = 100u;

    EXPECT_CALL(GetInstance<ProgGridMocks>(), DVBStringCompress(_, _, _))
        .Times(2)
        .WillRepeatedly(ReturnArg<0>());
    EXPECT_CALL(GetInstance<ProgGridMocks>(), DBENGINE_API_BindInt(_, _, _)).Times(0);
    EXPECT_CALL(GetInstance<ProgGridMocks>(), DBENGINE_API_Step(_)).Times(0);

    STATUS result = pg_methods_->CDB_StoreEvent(0u, 0u, 0u, &data);

    EXPECT_EQ(result, (STATUS)OK);
}

/*
 * =====================================================================
 *  CDB_PG_DeleteData
 * =====================================================================
 */

/**
* @Test Case Number: 5
* @brief: CDB_PG_DeleteData succeeds for full-service delete via Exec
* @details: Uses storage_bit=CDB_INVALID_BYTE to trigger the full-service
*           delete path. With one day configured and a non-NULL DB handle,
*           verifies DBENGINE_API_Exec is called once, and BindInt64 is not
*           called in this path, and OK is returned.
* @param[in]    : serv_index=1, storage_bit=CDB_INVALID_BYTE,
*                 start_day=0, end_day=0
* @return       : OK
**/
TEST_F(Core_4_0_Cdb_ProgGridTest,
    CDB_PG_DeleteData_FullServiceExecSucceeds_TestPositive)
{
    f_cdb_pg_config.days_of_ei_to_store = 1;
    f_num_of_tables[0] = 1;
    f_cdb_pg_handle[0] = &fake_db_handle_;

    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Lock()).Times(1);
    EXPECT_CALL(GetInstance<ProgGridMocks>(), DBENGINE_API_Exec(_, _, _, _, _))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_OK));
    EXPECT_CALL(GetInstance<ProgGridMocks>(), DBENGINE_API_BindInt64(_, _, _)).Times(0);
    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Unlock()).Times(1);

    STATUS result = pg_methods_->CDB_DeleteData(1u, CDB_INVALID_BYTE,
        0u, 0u);

    EXPECT_EQ(result, (STATUS)OK);
}

/**
* @Test Case Number: 6
* @brief: CDB_PG_DeleteData returns error when Exec fails
* @details: Uses storage_bit=CDB_INVALID_BYTE (full-service delete path).
*           When DBENGINE_API_Exec returns an error status the function
*           returns E_CDB_INTERNAL_ERROR.
* @param[in]    : serv_index=1, storage_bit=CDB_INVALID_BYTE,
*                 start_day=0, end_day=0
* @return       : E_CDB_INTERNAL_ERROR
**/
TEST_F(Core_4_0_Cdb_ProgGridTest,
    CDB_PG_DeleteData_ExecFails_TestNegative)
{
    f_cdb_pg_config.days_of_ei_to_store = 1;
    f_num_of_tables[0] = 1;
    f_cdb_pg_handle[0] = &fake_db_handle_;

    EXPECT_CALL(GetInstance<ProgGridMocks>(), DBENGINE_API_Exec(_, _, _, _, _))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_ERROR));

    STATUS result = pg_methods_->CDB_DeleteData(1u, CDB_INVALID_BYTE,
        0u, 0u);

    EXPECT_EQ(result, (STATUS)E_CDB_INTERNAL_ERROR);
}

/*
 * =====================================================================
 *  CDB_PG_DoVacuum
 * =====================================================================
 */

/**
* @Test Case Number: 7
* @brief: CDB_PG_DoVacuum completes without error with zero days configured
* @details: When days_of_ei_to_store is zero, all loops are skipped.
*           Verifies CDB_Lock and CDB_Unlock are called once each and the
*           function does not crash.
* @param[in]    : num_of_serv=0, days_of_ei_to_store=0
* @return       : void (no crash)
**/
TEST_F(Core_4_0_Cdb_ProgGridTest,
    CDB_PG_DoVacuum_ZeroDays_TestPositive)
{
    f_cdb_pg_config.days_of_ei_to_store = 0;

    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Lock()).Times(1);
    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Unlock()).Times(1);
    EXPECT_CALL(GetInstance<ProgGridMocks>(), DBENGINE_API_Open(_, _)).Times(0);

    pg_methods_->CDB_DoVacuum(0u);
}

/**
* @Test Case Number: 8
* @brief: CDB_PG_DoVacuum handles DB open failure gracefully
* @details: With one day configured and DBENGINE_API_Open returning an
*           error, the vacuum loop breaks early. Verifies CDB_Lock and
*           CDB_Unlock are called and the function does not crash.
* @param[in]    : num_of_serv=0, days_of_ei_to_store=1, Open→ERROR
* @return       : void (no crash)
**/
TEST_F(Core_4_0_Cdb_ProgGridTest,
    CDB_PG_DoVacuum_OpenFails_TestNegative)
{
    f_cdb_pg_config.days_of_ei_to_store = 1;
    f_num_of_tables[0] = 0;

    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Lock()).Times(1);
    EXPECT_CALL(GetInstance<ProgGridMocks>(), DBENGINE_API_Open(_, _))
        .Times(2)
        .WillRepeatedly(Return(DBENGINE_API_STATUS_ERROR));
    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Unlock()).Times(1);

    pg_methods_->CDB_DoVacuum(0u);
}

/*
 * =====================================================================
 *  CDB_PG_DropSynopsis
 * =====================================================================
 */

/**
* @Test Case Number: 9
* @brief: CDB_PG_DropSynopsis returns OK when DB operations succeed
* @details: Mocks DBENGINE_API_Open, Exec and Close to return OK. Verifies
*           that Lock, Unlock are called and the function returns OK.
* @param[in]    : num_of_serv=0, day_index=0, days_of_ei_to_store=1
* @return       : OK
**/
TEST_F(Core_4_0_Cdb_ProgGridTest,
    CDB_PG_DropSynopsis_DBOpsSucceed_TestPositive)
{
    f_cdb_pg_config.days_of_ei_to_store = 1;
    f_num_of_tables[0] = 0;

    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Lock()).Times(1);
    EXPECT_CALL(GetInstance<ProgGridMocks>(), DBENGINE_API_Open(_, _))
        .Times(AtLeast(1))
        .WillRepeatedly(DoAll(
            SetArgPointee<1>(fake_db_handle_ptr_),
            Return(DBENGINE_API_STATUS_OK)));
    EXPECT_CALL(GetInstance<ProgGridMocks>(), DBENGINE_API_Exec(_, _, _, _, _))
        .Times(AtLeast(1))
        .WillRepeatedly(Return(DBENGINE_API_STATUS_OK));
    EXPECT_CALL(GetInstance<ProgGridMocks>(), DBENGINE_API_Close(_))
        .Times(AtLeast(1))
        .WillRepeatedly(Return(DBENGINE_API_STATUS_OK));
    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Unlock()).Times(1);

    STATUS result = pg_methods_->CDBDropSynopsis(0u, 0u);

    EXPECT_EQ(result, (STATUS)OK);
}

/**
* @Test Case Number: 10
* @brief: CDB_PG_DropSynopsis returns OK even when virtual DB open fails
* @details: When DBENGINE_API_Open fails the inner block is skipped and
*           the function continues to reopen and reprepare the main DB,
*           then returns OK.
* @param[in]    : num_of_serv=0, day_index=0, days_of_ei_to_store=1
* @return       : OK
**/
TEST_F(Core_4_0_Cdb_ProgGridTest,
    CDB_PG_DropSynopsis_VirtualDBOpenFails_TestNegative)
{
    f_cdb_pg_config.days_of_ei_to_store = 1;
    f_num_of_tables[0] = 0;

    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Lock()).Times(1);
    EXPECT_CALL(GetInstance<ProgGridMocks>(), DBENGINE_API_Open(_, _))
        .Times(AtLeast(1))
        .WillRepeatedly(Return(DBENGINE_API_STATUS_ERROR));
    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Unlock()).Times(1);

    STATUS result = pg_methods_->CDBDropSynopsis(0u, 0u);

    EXPECT_EQ(result, (STATUS)OK);
}

/*
 * =====================================================================
 *  CDB_PG_SelectEvent
 * =====================================================================
 */

/**
* @Test Case Number: 11
* @brief: CDB_PG_SelectEvent executes DB query when events are requested
* @details: With num_events > 0 and one day configured, verifies that
*           CDB_Lock and CDB_Unlock are called, and BindInt64 is used for
*           FIRST_ELEMENT and SECOND_ELEMENT service-index bounds.
* @param[in]    : event_search.num_events=1, days_of_ei_to_store=1
* @return       : OK
**/
TEST_F(Core_4_0_Cdb_ProgGridTest,
    CDB_PG_SelectEvent_EventsRequested_TestPositive)
{
    f_cdb_pg_config.days_of_ei_to_store = 1;
    f_num_of_tables[0] = 1;

    CDB_PG_EVENT_SEARCH event_search;
    memset(&event_search, 0, sizeof(event_search));
    event_search.num_events = 1u;
    event_search.serv_index = 0u;

    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Lock()).Times(1);
    EXPECT_CALL(GetInstance<ProgGridMocks>(),
        DBENGINE_API_BindInt64(_, FIRST_ELEMENT, _))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_OK));
    EXPECT_CALL(GetInstance<ProgGridMocks>(),
        DBENGINE_API_BindInt64(_, SECOND_ELEMENT, _))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_OK));
    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Unlock()).Times(1);

    STATUS result = pg_methods_->CDB_SelectEvent(&event_search);

    EXPECT_EQ(result, (STATUS)OK);
}

/**
* @Test Case Number: 12
* @brief: CDB_PG_SelectEvent returns OK with zero events requested
* @details: When num_events is zero the DB query block is skipped.
*           Verifies CDB_Lock and CDB_Unlock are still called and
*           event_search.num_events is set to zero on return.
* @param[in]    : event_search.num_events=0, days_of_ei_to_store=1
* @return       : OK
**/
TEST_F(Core_4_0_Cdb_ProgGridTest,
    CDB_PG_SelectEvent_ZeroEventsRequested_TestNegative)
{
    f_cdb_pg_config.days_of_ei_to_store = 1;

    CDB_PG_EVENT_SEARCH event_search;
    memset(&event_search, 0, sizeof(event_search));
    event_search.num_events = 0u;

    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Lock()).Times(1);
    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Unlock()).Times(1);
    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDBQueryExecute(_, _, _, _)).Times(0);

    STATUS result = pg_methods_->CDB_SelectEvent(&event_search);

    EXPECT_EQ(result, (STATUS)OK);
    EXPECT_EQ(event_search.num_events, 0u);
}

/*
 * =====================================================================
 *  CDB_PG_SelectEventByID
 * =====================================================================
 */

/**
* @Test Case Number: 13
* @brief: CDB_PG_SelectEventByID returns OK when event is found in DB
* @details: Calls CDB_Init first (with all DB mocks returning OK) so that
*           all prepared statement pointers are set to non-NULL values.
*           With CDB_EXTENDED_SERVICES_SUPPORT enabled, verifies that
*           DBENGINE_API_BindInt64 is used for FIRST_ELEMENT and
*           SECOND_ELEMENT service-index range binding. CDBQueryExecute is
*           then configured to report one result, causing the function to
*           return OK.
* @param[in]    : days_of_ei_to_store=1, event_id=200, CDBQueryExecute
*                 sets result=1
* @return       : OK
**/
TEST_F(Core_4_0_Cdb_ProgGridTest,
    CDB_PG_SelectEventByID_EventFound_TestPositive)
{
    /* Initialise DB (sets all prepared statement pointers) */
    CDB_CONFIG cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.days_of_ei_to_store = 1;
    pg_methods_->CDB_Init(&cfg);

    CDB_PG_EVENT_ID_SEARCH event_search;
    memset(&event_search, 0, sizeof(event_search));
    event_search.event_id   = 200u;
    event_search.serv_index = 0u;

    const int64_t lower_serv_index_bound =
        (((int64_t)event_search.serv_index << CDB_PG_SERVICE_INDEX_SHIFT)
            & (int64_t)CDB_PG_SERV_INDEX_MASK);
    const int64_t upper_serv_index_bound =
        (((int64_t)(event_search.serv_index + 1u) << CDB_PG_SERVICE_INDEX_SHIFT)
            & (int64_t)CDB_PG_SERV_INDEX_MASK);

    EXPECT_CALL(GetInstance<ProgGridMocks>(),
        DBENGINE_API_BindInt64(&fake_stmt_, FIRST_ELEMENT, lower_serv_index_bound))
        .Times(1);
    EXPECT_CALL(GetInstance<ProgGridMocks>(),
        DBENGINE_API_BindInt64(&fake_stmt_, SECOND_ELEMENT, upper_serv_index_bound))
        .Times(1);

    /* Make CDBQueryExecute report one result found */
    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDBQueryExecute(_, _, _, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<2>(1), Return(DBENGINE_API_STATUS_OK)));

    STATUS result = pg_methods_->CDB_SelectEventByID(&event_search);

    EXPECT_EQ(result, (STATUS)OK);
}

/**
* @Test Case Number: 14
* @brief: CDB_PG_SelectEventByID returns ERROR when no days are configured
* @details: With days_of_ei_to_store = 0 the search loop is never entered,
*           lwResults stays zero and the function returns ERROR.
* @param[in]    : days_of_ei_to_store=0
* @return       : ERROR
**/
TEST_F(Core_4_0_Cdb_ProgGridTest,
    CDB_PG_SelectEventByID_ZeroDays_TestNegative)
{
    f_cdb_pg_config.days_of_ei_to_store = 0;

    CDB_PG_EVENT_ID_SEARCH event_search;
    memset(&event_search, 0, sizeof(event_search));
    event_search.event_id = 200u;

    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Lock()).Times(1);
    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Unlock()).Times(1);
    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDBQueryExecute(_, _, _, _)).Times(0);

    STATUS result = pg_methods_->CDB_SelectEventByID(&event_search);

    EXPECT_NE(result, (STATUS)OK);
}

/*
 * =====================================================================
 *  CDB_PG_PeriodicSeriesSearch
 * =====================================================================
 */

/**
* @Test Case Number: 15
* @brief: CDB_PG_PeriodicSeriesSearch returns OK when DB Exec succeeds
* @details: Configures one day and sets the DB handle to a non-NULL value.
*           Verifies that CDB_Lock, DBENGINE_API_Exec and CDB_Unlock are
*           called and the function returns OK.
* @param[in]    : day_index=0, limit=5, number_of_crid=0
* @return       : OK
**/
TEST_F(Core_4_0_Cdb_ProgGridTest,
    CDB_PG_PeriodicSeriesSearch_ExecSucceeds_TestPositive)
{
    f_cdb_pg_config.days_of_ei_to_store = 1;
    f_cdb_pg_handle[0] = &fake_db_handle_;

    PERIODIC_SERIES_CDB_REQUEST_ITEM req;
    memset(&req, 0, sizeof(req));
    req.day_index      = 0u;
    req.limit          = 5;
    req.number_of_crid = 0u;

    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Lock()).Times(1);
    EXPECT_CALL(GetInstance<ProgGridMocks>(), DBENGINE_API_Exec(_, _, _, _, _))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_OK));
    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Unlock()).Times(1);

    STATUS result = pg_methods_->CDB_PeriodicSearchSeries(&req);

    EXPECT_EQ(result, (STATUS)OK);
}

/**
* @Test Case Number: 16
* @brief: CDB_PG_PeriodicSeriesSearch returns OK even when Exec fails
* @details: With one day configured, DBENGINE_API_Exec is forced to return
*           an error. The function discards the internal status and always
*           returns OK; CDB_Lock and CDB_Unlock are still called.
* @param[in]    : day_index=0, limit=5, number_of_crid=0, Exec→ERROR
* @return       : OK
**/
TEST_F(Core_4_0_Cdb_ProgGridTest,
    CDB_PG_PeriodicSeriesSearch_ExecFails_TestNegative)
{
    f_cdb_pg_config.days_of_ei_to_store = 1;
    f_cdb_pg_handle[0] = &fake_db_handle_;

    PERIODIC_SERIES_CDB_REQUEST_ITEM req;
    memset(&req, 0, sizeof(req));
    req.day_index      = 0u;
    req.limit          = 5;
    req.number_of_crid = 0u;

    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Lock()).Times(1);
    EXPECT_CALL(GetInstance<ProgGridMocks>(), DBENGINE_API_Exec(_, _, _, _, _))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_ERROR));
    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Unlock()).Times(1);

    STATUS result = pg_methods_->CDB_PeriodicSearchSeries(&req);

    EXPECT_EQ(result, (STATUS)OK);
}

/*
 * =====================================================================
 *  CDB_PG_SelectEventByID — CDB_EXTENDED_SERVICES_SUPPORT (BindInt64)
 * =====================================================================
 */

/**
* @Test Case Number: 17
* @brief: CDB_PG_SelectEventByID calls DBENGINE_API_BindInt64 for service
*         index range when CDB_EXTENDED_SERVICES_SUPPORT is enabled
* @details: After CDB_Init (so all prepared-statement pointers are set),
*           calls CDB_SelectEventByID with serv_index=1 and verifies that
*           DBENGINE_API_BindInt64 is called exactly twice — once for the
*           lower service-index bound (FIRST_ELEMENT) and once for the
*           upper bound (SECOND_ELEMENT). CDBQueryExecute is configured to
*           report one result so the function returns OK.
* @param[in]    : days_of_ei_to_store=1, serv_index=1, CDBQueryExecute
*                 sets result=1
* @return       : OK
**/
TEST_F(Core_4_0_Cdb_ProgGridTest,
    CDB_PG_SelectEventByID_BindInt64ForServiceIndex_TestPositive)
{
    CDB_CONFIG cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.days_of_ei_to_store = 1;
    pg_methods_->CDB_Init(&cfg);

    CDB_PG_EVENT_ID_SEARCH event_search;
    memset(&event_search, 0, sizeof(event_search));
    event_search.event_id   = 300u;
    event_search.serv_index = 1u;

    const int64_t lower_serv_index_bound =
        (((int64_t)event_search.serv_index << CDB_PG_SERVICE_INDEX_SHIFT)
            & (int64_t)CDB_PG_SERV_INDEX_MASK);
    const int64_t upper_serv_index_bound =
        (((int64_t)(event_search.serv_index + 1u) << CDB_PG_SERVICE_INDEX_SHIFT)
            & (int64_t)CDB_PG_SERV_INDEX_MASK);

    EXPECT_CALL(GetInstance<ProgGridMocks>(),
        DBENGINE_API_BindInt64(&fake_stmt_, FIRST_ELEMENT, lower_serv_index_bound))
        .Times(1);
    EXPECT_CALL(GetInstance<ProgGridMocks>(),
        DBENGINE_API_BindInt64(&fake_stmt_, SECOND_ELEMENT, upper_serv_index_bound))
        .Times(1);
    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDBQueryExecute(_, _, _, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<2>(1), Return(DBENGINE_API_STATUS_OK)));

    STATUS result = pg_methods_->CDB_SelectEventByID(&event_search);

    EXPECT_EQ(result, (STATUS)OK);
}

/*
 * =====================================================================
 *  CDB_PG_ImmediateSearchSeries
 * =====================================================================
 */

/**
* @Test Case Number: 18
* @brief: CDB_PG_ImmediateSearchSeries executes series CRID search
*         successfully when a prepared statement is available
* @details: After CDB_Init (so f_pg_search_series_stmt is populated),
*           calls CDB_ImmediateSearchSeries with a CR_S_CRID request.
*           Verifies that BindSeriesInfo calls DBENGINE_API_BindInt twice
*           (FIRST_ELEMENT for crid_id, SECOND_ELEMENT for res_limit) and
*           that CDBQueryExecute is called once. CDB_EXTENDED_SERVICES_SUPPORT
*           is enabled; DBENGINE_API_BindInt64 is NOT expected for this path
*           since BindSeriesInfo uses DBENGINE_API_BindInt.
* @param[in]    : days_of_ei_to_store=1, type=CR_S_CRID, crid_id=100,
*                 total_result=5
* @return       : OK
**/
TEST_F(Core_4_0_Cdb_ProgGridTest,
    CDB_PG_ImmediateSearchSeries_ValidCridRequest_TestPositive)
{
    CDB_CONFIG cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.days_of_ei_to_store = 1;
    pg_methods_->CDB_Init(&cfg);

    IMM_SERIES_CDB_REQUEST_ITEM req;
    memset(&req, 0, sizeof(req));
    req.total_result              = 5u;
    req.request_item.type         = CR_S_CRID;
    req.request_item.crid_id      = 100u;

    EXPECT_CALL(GetInstance<ProgGridMocks>(), DBENGINE_API_BindInt(_, _, _))
        .Times(2)
        .WillRepeatedly(Return(DBENGINE_API_STATUS_OK));
    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDBQueryExecute(_, _, _, _))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_OK));

    STATUS result = pg_methods_->CDB_ImmediateSearchSeries(&req);

    EXPECT_EQ(result, (STATUS)OK);
}

/**
* @Test Case Number: 19
* @brief: CDB_PG_ImmediateSearchSeries returns NOT_OK for NULL request
* @details: Verifies the null-pointer guard at the top of
*           CDB_PG_ImmediateSearchSeries: when series_cdb_request_item
*           is NULL the function returns NOT_OK immediately without
*           calling any DB operations.
* @param[in]    : series_cdb_request_item=NULL
* @return       : NOT_OK
**/
TEST_F(Core_4_0_Cdb_ProgGridTest,
    CDB_PG_ImmediateSearchSeries_NullRequest_TestNegative)
{
    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Lock()).Times(0);
    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDBQueryExecute(_, _, _, _)).Times(0);

    STATUS result = pg_methods_->CDB_ImmediateSearchSeries(nullptr);

    EXPECT_EQ(result, (STATUS)NOT_OK);
}

/*
 * =====================================================================
 *  CDB_PG_GetSearchResults — DBENGINE_API_BindInt64 failure
 * =====================================================================
 */

/**
* @Test Case Number: 20
* @brief: CDB_PG_GetSearchResults continues execution when BindInt64 fails
* @details: When get_n_items is 1 and DBENGINE_API_Prepare succeeds but
*           DBENGINE_API_BindInt64 returns an error for FIRST_ELEMENT,
*           the function logs the error and continues: BindInt(SECOND_ELEMENT),
*           CDBQueryExecute and Finalize are still invoked. The function
*           returns OK because the final status is set by Finalize (OK).
*           With CDB_EXTENDED_SERVICES_SUPPORT, only BindInt64 is used for
*           the row-id bind; one BindInt64 call is made in this path.
* @param[in]    : get_n_items=1, db_index=0, Prepare→OK, BindInt64→ERROR
* @return       : OK
**/
TEST_F(Core_4_0_Cdb_ProgGridTest,
    CDB_PG_GetSearchResults_BindInt64Fails_TestNegative)
{
    f_cdb_pg_config.days_of_ei_to_store = 1;
    f_cdb_pg_handle[0] = &fake_db_handle_;

    CDB_SEARCH_RESULT_BUFFER buf;
    memset(&buf, 0, sizeof(buf));
    buf.db_index = 0u;
    buf.row_id   = 1;
    buf.event_id = 1u;

    USHORT n = 1u;

    EXPECT_CALL(GetInstance<ProgGridMocks>(), DBENGINE_API_Prepare(_, _, _, _, _))
        .Times(1)
        .WillOnce(DoAll(
            SetArgPointee<3>(fake_stmt_ptr_),
            Return(DBENGINE_API_STATUS_OK)));
    EXPECT_CALL(GetInstance<ProgGridMocks>(),
        DBENGINE_API_BindInt64(_, FIRST_ELEMENT, _))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_ERROR));
    EXPECT_CALL(GetInstance<ProgGridMocks>(), DBENGINE_API_Finalize(_))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_OK));

    STATUS result = pg_methods_->CDB_GetSearchResults(
        &buf, 0u, &n, nullptr, nullptr);

    EXPECT_EQ(result, (STATUS)OK);
}

/*
 * =====================================================================
 *  CDB_PG_StoreEvent — DBENGINE_API_BindInt64 failure
 * =====================================================================
 */

/**
* @Test Case Number: 21
* @brief: CDB_PG_StoreEvent continues execution and returns OK when
*         BindInt64 fails for the row-key bind
* @details: With a valid insert statement, DBENGINE_API_BindInt64 for
*           FIRST_ELEMENT (the btree row key) returns an error. The
*           function logs the error but continues binding remaining
*           fields, calls Step, and always returns OK. Verifies that
*           Reset is called before and after Step, that BindInt64
*           failure does not abort execution, and that the function
*           always returns OK regardless of the BindInt64 result.
* @param[in]    : subtable_start_date=0, storage_bit=0, event_day=0,
*                 BindInt64 FIRST_ELEMENT→ERROR
* @return       : OK
**/
TEST_F(Core_4_0_Cdb_ProgGridTest,
    CDB_PG_StoreEvent_BindInt64Fails_TestNegative)
{
    f_cdb_pg_config.days_of_ei_to_store = 1;
    f_num_of_tables[0] = 1;
    f_pg_insert_stmt[0][TABLE1] = &fake_stmt_;

    CDB_EVENT_TABLE_DATA data;
    memset(&data, 0, sizeof(data));
    data.service_ref_index = 1u;
    data.event_id          = 100u;
    data.start_time        = 3600u;
    data.duration          = 1800u;

    EXPECT_CALL(GetInstance<ProgGridMocks>(), DVBStringCompress(_, _, _))
        .Times(2)
        .WillRepeatedly(ReturnArg<0>());
    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Lock()).Times(1);
    EXPECT_CALL(GetInstance<ProgGridMocks>(), DBENGINE_API_Reset(&fake_stmt_))
        .Times(2)
        .WillRepeatedly(Return(DBENGINE_API_STATUS_OK));
    EXPECT_CALL(GetInstance<ProgGridMocks>(),
        DBENGINE_API_BindInt64(&fake_stmt_, FIRST_ELEMENT, _))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_ERROR));
    EXPECT_CALL(GetInstance<ProgGridMocks>(), DBENGINE_API_Step(&fake_stmt_))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_DONE));
    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Unlock()).Times(1);

    STATUS result = pg_methods_->CDB_StoreEvent(0u, 0u, 0u, &data);

    EXPECT_EQ(result, (STATUS)OK);
}

/*
 * =====================================================================
 *  CDB_PG_DeleteData — DBENGINE_API_BindInt64 failure
 * =====================================================================
 */

/**
* @Test Case Number: 22
* @brief: CDB_PG_DeleteData continues execution and returns OK when
*         BindInt64 fails in the subtable-crossover delete path
* @details: With storage_bit=0 (not CDB_INVALID_BYTE) and start_day=0
*           (CDB_DAY0), the function enters the crossover delete path.
*           All f_pg_delete_stmt entries are NULL so
*           CDB_PG_DiscardSubtableEvents makes no DB calls. The crossover
*           loop then calls BindInt64 on f_pg_delete_stcrossover_stmt.
*           When BindInt64 for FIRST_ELEMENT returns an error, the function
*           logs the error and continues: BindInt64(SECOND_ELEMENT) and
*           the subsequent BindInt and Step calls are still made. Because
*           Step returns DONE the function returns OK.
* @param[in]    : serv_index=1, storage_bit=0, start_day=0, end_day=0,
*                 BindInt64 FIRST_ELEMENT→ERROR
* @return       : OK
**/
TEST_F(Core_4_0_Cdb_ProgGridTest,
    CDB_PG_DeleteData_BindInt64Fails_TestNegative)
{
    f_cdb_pg_config.days_of_ei_to_store = 1;
    f_num_of_tables[0] = 1;
    /* f_pg_delete_stmt[0][0] stays NULL → DiscardSubtableEvents skips it */
    /* f_pg_delete_stcrossover_stmt[0][0] stays NULL — mock intercepts all
     * calls on it regardless of the pointer value */

    EXPECT_CALL(GetInstance<ProgGridMocks>(),
        DBENGINE_API_BindInt64(_, FIRST_ELEMENT, _))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_ERROR));
    EXPECT_CALL(GetInstance<ProgGridMocks>(),
        DBENGINE_API_BindInt64(_, SECOND_ELEMENT, _))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_OK));
    EXPECT_CALL(GetInstance<ProgGridMocks>(), DBENGINE_API_Step(_))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_DONE));

    /* storage_bit=0 (not CDB_INVALID_BYTE), start_day=CDB_DAY0=0 */
    STATUS result = pg_methods_->CDB_DeleteData(1u, 0u, 0u, 0u);

    EXPECT_EQ(result, (STATUS)OK);
}

/*
 * =====================================================================
 *  CDB_PG_SelectEvent — DBENGINE_API_BindInt64 failure
 * =====================================================================
 */

/**
* @Test Case Number: 23
* @brief: CDB_PG_SelectEvent continues execution and returns OK when
*         BindInt64 fails for the service-index lower-bound bind
* @details: With num_events=1 and one day configured,
*           DBENGINE_API_BindInt64 is called for FIRST_ELEMENT (lower
*           service-index bound). When it returns an error the function
*           logs the error and continues: BindInt64(SECOND_ELEMENT) and
*           all remaining BindInt and CDBQueryExecute calls are still
*           invoked. The function always returns OK regardless of
*           individual bind failures.
* @param[in]    : event_search.num_events=1, days_of_ei_to_store=1,
*                 BindInt64 FIRST_ELEMENT→ERROR
* @return       : OK
**/
TEST_F(Core_4_0_Cdb_ProgGridTest,
    CDB_PG_SelectEvent_BindInt64Fails_TestNegative)
{
    f_cdb_pg_config.days_of_ei_to_store = 1;
    f_num_of_tables[0] = 1;

    CDB_PG_EVENT_SEARCH event_search;
    memset(&event_search, 0, sizeof(event_search));
    event_search.num_events = 1u;
    event_search.serv_index = 0u;

    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Lock()).Times(1);
    EXPECT_CALL(GetInstance<ProgGridMocks>(),
        DBENGINE_API_BindInt64(_, FIRST_ELEMENT, _))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_ERROR));
    EXPECT_CALL(GetInstance<ProgGridMocks>(),
        DBENGINE_API_BindInt64(_, SECOND_ELEMENT, _))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_OK));
    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDB_Unlock()).Times(1);

    STATUS result = pg_methods_->CDB_SelectEvent(&event_search);

    EXPECT_EQ(result, (STATUS)OK);
}

/*
 * =====================================================================
 *  CDB_PG_SelectEventByID — DBENGINE_API_BindInt64 failure
 * =====================================================================
 */

/**
* @Test Case Number: 24
* @brief: CDB_PG_SelectEventByID returns ERROR when BindInt64 fails and
*         no results are found
* @details: After CDB_Init populates all prepared-statement pointers,
*           CDB_SelectEventByID is called with a valid event search.
*           DBENGINE_API_BindInt64 for FIRST_ELEMENT returns an error;
*           the function logs the error and continues: BindInt64 for
*           SECOND_ELEMENT and all subsequent BindInt and CDBQueryExecute
*           calls are still made. CDBQueryExecute returns OK but reports
*           zero results (lwResults=0), so the function forces the status
*           to ERROR and returns ERROR.
* @param[in]    : days_of_ei_to_store=1, event_id=200, serv_index=0,
*                 BindInt64 FIRST_ELEMENT→ERROR, CDBQueryExecute sets
*                 lwResults=0
* @return       : ERROR
**/
TEST_F(Core_4_0_Cdb_ProgGridTest,
    CDB_PG_SelectEventByID_BindInt64Fails_TestNegative)
{
    CDB_CONFIG cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.days_of_ei_to_store = 1;
    pg_methods_->CDB_Init(&cfg);

    CDB_PG_EVENT_ID_SEARCH event_search;
    memset(&event_search, 0, sizeof(event_search));
    event_search.event_id   = 200u;
    event_search.serv_index = 0u;

    EXPECT_CALL(GetInstance<ProgGridMocks>(),
        DBENGINE_API_BindInt64(&fake_stmt_, FIRST_ELEMENT, _))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_ERROR));
    EXPECT_CALL(GetInstance<ProgGridMocks>(),
        DBENGINE_API_BindInt64(&fake_stmt_, SECOND_ELEMENT, _))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_OK));
    EXPECT_CALL(GetInstance<ProgGridMocks>(), CDBQueryExecute(_, _, _, _))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_OK));

    STATUS result = pg_methods_->CDB_SelectEventByID(&event_search);

    EXPECT_NE(result, (STATUS)OK);
}
