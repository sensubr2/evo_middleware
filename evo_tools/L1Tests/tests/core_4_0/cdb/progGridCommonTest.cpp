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
 * progGridCommonTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 2026-07-13
 *
 * @brief This file contains the Test case implementation for core_4_0/cdb/code/proggrid_common.c file.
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
    extern DBENGINE_API_Stmt       *f_pg_delete_stmt[CDB_EI_MAX_NUMBER_OF_DAYS][NUM_OF_TABLES];
}

/* -----------------------------------------------------------------------
 * Combined NiceMock wrapper used as the EvoBaseFixture type parameter
 * -----------------------------------------------------------------------*/
class ProgGridCommonMocks
    : public ::testing::NiceMock<Core_4_0_Cdb_ProgGridMock>
{};

/* -----------------------------------------------------------------------
 * Test fixture
 * -----------------------------------------------------------------------*/
class Core_4_0_Cdb_ProgGridCommonTest
    : public EvoBaseFixture<ProgGridCommonMocks>
{
protected:
    void SetUp() override
    {
        memset(&f_cdb_pg_config, 0, sizeof(f_cdb_pg_config));
        memset(f_num_of_tables, 0, sizeof(f_num_of_tables));
        memset(f_cdb_pg_handle, 0, sizeof(f_cdb_pg_handle));
        memset(f_pg_delete_stmt, 0, sizeof(f_pg_delete_stmt));
    }

    void TearDown() override
    {
        memset(&f_cdb_pg_config, 0, sizeof(f_cdb_pg_config));
        memset(f_num_of_tables, 0, sizeof(f_num_of_tables));
        memset(f_cdb_pg_handle, 0, sizeof(f_cdb_pg_handle));
        memset(f_pg_delete_stmt, 0, sizeof(f_pg_delete_stmt));
    }

    /* Fake statement handle — non-NULL pointer value used as a dummy stmt */
    DBENGINE_API_Stmt fake_stmt_ = 42u;
};

/*
 * =====================================================================
 *  CDB_PG_GenerateRowId (extended services — 64-bit service index)
 * =====================================================================
 */

/**
* @Test Case Number: 1
* @brief: CDB_PG_GenerateRowId encodes service_ref_index > 1023 correctly
* @details: With CDB_EXTENDED_SERVICES_SUPPORT, CDB_PG_SERV_INDEX_MASK is
*           widened to 0xFFE00000 (11-bit field), allowing service indices
*           up to 2047. Verifies that service_ref_index=1024 (0x400) sets
*           bit 31 in the 64-bit key, which would have been silently
*           discarded under the original 32-bit / 10-bit mask.
* @param[in]    : storage_bit=0, service_ref_index=1024, etime=0, day_offset=0
* @return       : key == 0x80000000LL
**/
TEST_F(Core_4_0_Cdb_ProgGridCommonTest,
    CDB_PG_GenerateRowId_LargeServiceIndex_TestPositive)
{
    int64_t key = 0;

    CDB_PG_GenerateRowId(0u, 1024u, 0u, 0u, &key);

    /* ((int64_t)1024 << 21) & (int64_t)0xFFE00000
     *   = 0x80000000 & 0xFFE00000 = 0x80000000 */
    EXPECT_EQ(key, (int64_t)0x80000000LL);
}

/*
 * =====================================================================
 *  CDB_PG_GenerateRowId
 * =====================================================================
 */

/**
* @Test Case Number: 2
* @brief: CDB_PG_GenerateRowId produces correct row-id with valid inputs
* @details: Verifies that the bit-field packing of service_ref_index,
*           storage_bit, day_offset and etime produces the expected
*           composite integer key. With CDB_EXTENDED_SERVICES_SUPPORT
*           the key is int64_t and CDB_PG_SERV_INDEX_MASK is 0xFFE00000.
* @param[in]    : storage_bit=1, service_ref_index=1, etime=100, day_offset=1
* @return       : key == 0x00260064
**/
TEST_F(Core_4_0_Cdb_ProgGridCommonTest,
    CDB_PG_GenerateRowId_ValidInputs_TestPositive)
{
    int64_t key = 0;

    CDB_PG_GenerateRowId(1u, 1u, 100u, 1u, &key);

    /* Expected value:
     * service_ref_index=1 → ((int64_t)1 << 21) & 0xFFE00000 = 0x00200000
     * storage_bit=1       → (1 << 17) & 0x00020000 = 0x00020000
     * day_offset=1        → (1 << 18) & 0x001C0000 = 0x00040000
     * etime=100           → (100 << 0) & 0x0001FFFF = 0x00000064
     * total = 0x00260064 */
    EXPECT_EQ(key, (int64_t)0x00260064);
}

/**
* @Test Case Number: 3
* @brief: CDB_PG_GenerateRowId with all-zero inputs produces zero key
* @details: Verifies boundary case where every field is zero, resulting
*           in a key value of zero after all mask operations. The key
*           type is int64_t with CDB_EXTENDED_SERVICES_SUPPORT.
* @param[in]    : storage_bit=0, service_ref_index=0, etime=0, day_offset=0
* @return       : key == 0
**/
TEST_F(Core_4_0_Cdb_ProgGridCommonTest,
    CDB_PG_GenerateRowId_AllZeroInputs_TestPositive)
{
    int64_t key = 0xDEAD;

    CDB_PG_GenerateRowId(0u, 0u, 0u, 0u, &key);

    EXPECT_EQ(key, (int64_t)0);
}

/*
 * =====================================================================
 *  CDB_PG_DiscardSubtableEvents
 * =====================================================================
 */

/**
* @Test Case Number: 4
* @brief: CDB_PG_DiscardSubtableEvents succeeds when DB step returns DONE
* @details: With one day configured and a non-NULL delete statement,
*           verifies that Reset, 2× BindInt64 (for service index bounds)
*           and 3× BindInt (for storage bit, day offsets) and Step are
*           called and the function returns OK.
*           With CDB_EXTENDED_SERVICES_SUPPORT, FIRST and SECOND elements
*           use DBENGINE_API_BindInt64 for 64-bit service index encoding.
* @param[in]    : start_day=0, end_day=0, serv_index=1, storage_bit=1
* @return       : OK
**/
TEST_F(Core_4_0_Cdb_ProgGridCommonTest,
    CDB_PG_DiscardSubtableEvents_StepSucceeds_TestPositive)
{
    f_cdb_pg_config.days_of_ei_to_store = 1;
    f_num_of_tables[0] = 1;
    f_pg_delete_stmt[0][0] = &fake_stmt_;

    EXPECT_CALL(GetInstance<ProgGridCommonMocks>(), DBENGINE_API_Reset(&fake_stmt_))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_OK));
    EXPECT_CALL(GetInstance<ProgGridCommonMocks>(), DBENGINE_API_BindInt64(&fake_stmt_, _, _))
        .Times(2)
        .WillRepeatedly(Return(DBENGINE_API_STATUS_OK));
    EXPECT_CALL(GetInstance<ProgGridCommonMocks>(), DBENGINE_API_BindInt(&fake_stmt_, _, _))
        .Times(3)
        .WillRepeatedly(Return(DBENGINE_API_STATUS_OK));
    EXPECT_CALL(GetInstance<ProgGridCommonMocks>(), DBENGINE_API_Step(&fake_stmt_))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_DONE));

    STATUS result = CDB_PG_DiscardSubtableEvents(f_pg_delete_stmt,
        0u, 0u, 1u, 1u);

    EXPECT_EQ(result, (STATUS)OK);
}

/**
* @Test Case Number: 5
* @brief: CDB_PG_DiscardSubtableEvents returns error when DB step fails
* @details: With one day configured and a non-NULL delete statement,
*           verifies that when Step returns a non-DONE status the function
*           calls Reset again and returns E_CDB_INTERNAL_ERROR.
*           With CDB_EXTENDED_SERVICES_SUPPORT, FIRST and SECOND bind
*           positions use DBENGINE_API_BindInt64.
* @param[in]    : start_day=0, end_day=0, serv_index=1, storage_bit=1
* @return       : E_CDB_INTERNAL_ERROR
**/
TEST_F(Core_4_0_Cdb_ProgGridCommonTest,
    CDB_PG_DiscardSubtableEvents_StepFails_TestNegative)
{
    f_cdb_pg_config.days_of_ei_to_store = 1;
    f_num_of_tables[0] = 1;
    f_pg_delete_stmt[0][0] = &fake_stmt_;

    EXPECT_CALL(GetInstance<ProgGridCommonMocks>(), DBENGINE_API_Reset(&fake_stmt_))
        .Times(2)
        .WillRepeatedly(Return(DBENGINE_API_STATUS_OK));
    EXPECT_CALL(GetInstance<ProgGridCommonMocks>(), DBENGINE_API_BindInt64(&fake_stmt_, _, _))
        .Times(2)
        .WillRepeatedly(Return(DBENGINE_API_STATUS_OK));
    EXPECT_CALL(GetInstance<ProgGridCommonMocks>(), DBENGINE_API_BindInt(&fake_stmt_, _, _))
        .Times(3)
        .WillRepeatedly(Return(DBENGINE_API_STATUS_OK));
    EXPECT_CALL(GetInstance<ProgGridCommonMocks>(), DBENGINE_API_Step(&fake_stmt_))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_ERROR));

    STATUS result = CDB_PG_DiscardSubtableEvents(f_pg_delete_stmt,
        0u, 0u, 1u, 1u);

    EXPECT_EQ(result, (STATUS)E_CDB_INTERNAL_ERROR);
}

/**
* @Test Case Number: 6
* @brief: CDB_PG_DiscardSubtableEvents continues execution and returns OK
*         when BindInt64 fails for the service-index lower-bound bind
* @details: With one day configured and a non-NULL delete statement,
*           DBENGINE_API_BindInt64 for FIRST_ELEMENT (lower service-index
*           bound) returns an error. The function logs the error and
*           continues: BindInt64(SECOND_ELEMENT), all three BindInt calls
*           and Step are still invoked. Because Step returns DONE the
*           function returns OK, confirming that a BindInt64 failure alone
*           does not abort the delete sequence.
*           With CDB_EXTENDED_SERVICES_SUPPORT, both FIRST and SECOND bind
*           positions use DBENGINE_API_BindInt64.
* @param[in]    : start_day=0, end_day=0, serv_index=1, storage_bit=1,
*                 BindInt64 FIRST_ELEMENT→ERROR
* @return       : OK
**/
TEST_F(Core_4_0_Cdb_ProgGridCommonTest,
    CDB_PG_DiscardSubtableEvents_BindInt64Fails_TestNegative)
{
    f_cdb_pg_config.days_of_ei_to_store = 1;
    f_num_of_tables[0] = 1;
    f_pg_delete_stmt[0][0] = &fake_stmt_;

    EXPECT_CALL(GetInstance<ProgGridCommonMocks>(), DBENGINE_API_Reset(&fake_stmt_))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_OK));
    EXPECT_CALL(GetInstance<ProgGridCommonMocks>(),
        DBENGINE_API_BindInt64(&fake_stmt_, _, _))
        .Times(2)
        .WillOnce(Return(DBENGINE_API_STATUS_ERROR))
        .WillOnce(Return(DBENGINE_API_STATUS_OK));
    EXPECT_CALL(GetInstance<ProgGridCommonMocks>(), DBENGINE_API_BindInt(&fake_stmt_, _, _))
        .Times(3)
        .WillRepeatedly(Return(DBENGINE_API_STATUS_OK));
    EXPECT_CALL(GetInstance<ProgGridCommonMocks>(), DBENGINE_API_Step(&fake_stmt_))
        .Times(1)
        .WillOnce(Return(DBENGINE_API_STATUS_DONE));

    STATUS result = CDB_PG_DiscardSubtableEvents(f_pg_delete_stmt,
        0u, 0u, 1u, 1u);

    EXPECT_EQ(result, (STATUS)OK);
}
