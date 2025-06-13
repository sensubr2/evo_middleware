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
 * dvbsimTest.cpp
 * ============================
 *
 * @Author - Gemini Code Assist
 * @Created date - 2025-06-09
 *
 * @brief This file contains the Test case implementation for AppEngine/code/si/dvbsim.c file.
 * It has UNIT test cases for ENGAPIDvbSimGetSITableLoadStatus.
 */

#include "dvbsimMock.h"

namespace {
class AppEngineDvbsimMocks : public ::testing::NiceMock<AppEngine_dvbsimMock>
{
public:
    AppEngineDvbsimMocks() {}
    ~AppEngineDvbsimMocks() {}
};

class AppEngineDvbsimTest : public EvoBaseFixture<AppEngineDvbsimMocks>
{
    public:
        void SetUp(){}
        void TearDown(){}

        // Helper function to test ENGAPIDvbSimGetSITableLoadStatus for a given table ID and expected state
        void TestTableLoadStatusHelper(SITableID table_id, BOOLEAN initial_set_state, BOOLEAN expected_is_loaded_value);
};

void AppEngineDvbsimTest::TestTableLoadStatusHelper(SITableID table_id, BOOLEAN initial_set_state, BOOLEAN expected_is_loaded_value)
{
    BOOLEAN is_loaded_output = (expected_is_loaded_value == TRUE) ? (BOOLEAN)FALSE : (BOOLEAN)TRUE; // Initialize to opposite
    STATUS get_status_result = ERROR; // Initialize to ERROR to ensure we check the result
    BOOLEAN reset_state = (BOOLEAN)FALSE; // Initialize reset state, cast to BOOLEAN

    // Setup: Call ENGAPIDvbSimSetSITableLoadStatus to set the internal f_si_table_load_status
    // Mock SDBM_API_SetSITableLoadStatus if table_id is NIT or BAT
    if (table_id == NIT_TABLE_ID) {
        EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), SDBM_API_SetSITableLoadStatus(SDBM_SI_TABLE_INDEX_NIT, initial_set_state))
            .Times(1)
            .WillOnce(Return(OK));
    } else if (table_id == BAT_TABLE_ID) {
        EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), SDBM_API_SetSITableLoadStatus(SDBM_SI_TABLE_INDEX_BAT, initial_set_state))
            .Times(1)
            .WillOnce(Return(OK));
    }
    // For other table IDs, ENGAPIDvbSimSetSITableLoadStatus doesn't call SDBM_API_SetSITableLoadStatus

    ASSERT_EQ(OK, ENGAPIDvbSimSetSITableLoadStatus(table_id, initial_set_state));

    // Action: Call the function under test
    get_status_result = ENGAPIDvbSimGetSITableLoadStatus(table_id, &is_loaded_output);

    // Assertions
    EXPECT_EQ(OK, get_status_result);
    EXPECT_EQ(expected_is_loaded_value, is_loaded_output);

    // Teardown: Reset the status by calling ENGAPIDvbSimSetSITableLoadStatus again
    // This is important to isolate tests.

    reset_state = (initial_set_state == TRUE) ? (BOOLEAN)FALSE : (BOOLEAN)TRUE;
    if (table_id == NIT_TABLE_ID) {
        EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), SDBM_API_SetSITableLoadStatus(SDBM_SI_TABLE_INDEX_NIT, reset_state))
            .WillOnce(Return(OK));
    } else if (table_id == BAT_TABLE_ID) {
        EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(), SDBM_API_SetSITableLoadStatus(SDBM_SI_TABLE_INDEX_BAT, reset_state))
            .WillOnce(Return(OK));
    }
    ASSERT_EQ(OK, ENGAPIDvbSimSetSITableLoadStatus(table_id, reset_state));
}

} // anonymous namespace

/**************************************************************************************************
* Unit Test functions for ENGAPIDvbSimGetSITableLoadStatus function
*
* ENGAPIDvbSimGetSITableLoadStatus:
*       This function retrieves the load status of a specific SI table.
**************************************************************************************************/

/**
* @test Case Number: 1
* @brief: Test with NULL output parameter for is_loaded.
* @details: Verify that the function returns ERROR when is_loaded is NULL.
* @param[in] table_id SITableID used for the test.
* @param[in] NULL The output parameter is_loaded is passed as NULL.
* @return None.
**/
TEST_F(AppEngineDvbsimTest, GetSITableLoadStatus_NullOutputParam_ReturnsError)
{
    SITableID table_id = NIT_TABLE_ID; // Any valid table ID

    // Action: Call with NULL output parameter
    STATUS result = ENGAPIDvbSimGetSITableLoadStatus(table_id, NULL);

    // Assertions
    EXPECT_EQ(ERROR, result);
}

/**
* @test Case Number: 2
* @brief: Test with an invalid SI Table ID.
* @details: Verify that the function returns ERROR and is_loaded is set to FALSE.
* @param[in] table_id An invalid SITableID (0xFFFF) is used.
* @param[in] is_loaded Address of a BOOLEAN variable to store the output.
* @return None.
**/
TEST_F(AppEngineDvbsimTest, GetSITableLoadStatus_InvalidTableId_ReturnsErrorAndFalse)
{
    SITableID table_id = (SITableID)0xFFFF; // An invalid table ID
    BOOLEAN is_loaded = (BOOLEAN)TRUE; // Initialize to ensure it's set by the function

    // Action
    STATUS result = ENGAPIDvbSimGetSITableLoadStatus(table_id, &is_loaded);

    // Assertions
    EXPECT_EQ(ERROR, result);
    EXPECT_FALSE(is_loaded); // Function initializes *is_loaded to FALSE if not NULL
}

// --- Test cases for NIT_TABLE_ID ---
/**
* @test Case Number: 3
* @brief Test ENGAPIDvbSimGetSITableLoadStatus for NIT_TABLE_ID when its status is set to TRUE.
* @details This test uses TestTableLoadStatusHelper to set NIT table status to TRUE,
*          then verifies that ENGAPIDvbSimGetSITableLoadStatus returns TRUE.
* @param[in] NIT_TABLE_ID The SI table ID for NIT.
* @param[in] TRUE The initial load status to set for the table.
* @param[in] TRUE The expected load status to be retrieved.
* @return None.
**/
TEST_F(AppEngineDvbsimTest, GetSITableLoadStatus_NIT_Loaded_ReturnsTrue)
{
    TestTableLoadStatusHelper(NIT_TABLE_ID, (BOOLEAN)TRUE, (BOOLEAN)TRUE);
}

/**
* @test Case Number: 4
* @brief Test ENGAPIDvbSimGetSITableLoadStatus for NIT_TABLE_ID when its status is set to FALSE.
* @details This test uses TestTableLoadStatusHelper to set NIT table status to FALSE,
*          then verifies that ENGAPIDvbSimGetSITableLoadStatus returns FALSE.
* @param[in] NIT_TABLE_ID The SI table ID for NIT.
* @param[in] FALSE The initial load status to set for the table.
* @param[in] FALSE The expected load status to be retrieved.
* @return None.
**/
TEST_F(AppEngineDvbsimTest, GetSITableLoadStatus_NIT_NotLoaded_ReturnsFalse)
{
    TestTableLoadStatusHelper(NIT_TABLE_ID, (BOOLEAN)FALSE, (BOOLEAN)FALSE);
}

// --- Test cases for BAT_TABLE_ID ---
/**
* @test Case Number: 5
* @brief Test ENGAPIDvbSimGetSITableLoadStatus for BAT_TABLE_ID when its status is set to TRUE.
* @details This test uses TestTableLoadStatusHelper to set BAT table status to TRUE,
*          then verifies that ENGAPIDvbSimGetSITableLoadStatus returns TRUE.
* @param[in] BAT_TABLE_ID The SI table ID for BAT.
* @param[in] TRUE The initial load status to set for the table.
* @param[in] TRUE The expected load status to be retrieved.
* @return None.
**/
TEST_F(AppEngineDvbsimTest, GetSITableLoadStatus_BAT_Loaded_ReturnsTrue)
{
    TestTableLoadStatusHelper(BAT_TABLE_ID, (BOOLEAN)TRUE, (BOOLEAN)TRUE);
}

/**
* @test Case Number: 6
* @brief Test ENGAPIDvbSimGetSITableLoadStatus for BAT_TABLE_ID when its status is set to FALSE.
* @details This test uses TestTableLoadStatusHelper to set BAT table status to FALSE,
*          then verifies that ENGAPIDvbSimGetSITableLoadStatus returns FALSE.
* @param[in] BAT_TABLE_ID The SI table ID for BAT.
* @param[in] FALSE The initial load status to set for the table.
* @param[in] FALSE The expected load status to be retrieved.
* @return None.
**/
TEST_F(AppEngineDvbsimTest, GetSITableLoadStatus_BAT_NotLoaded_ReturnsFalse)
{
    TestTableLoadStatusHelper(BAT_TABLE_ID, (BOOLEAN)FALSE, (BOOLEAN)FALSE);
}

// --- Test cases for SDT_TABLE_ID ---
/**
* @test Case Number: 7
* @brief Test ENGAPIDvbSimGetSITableLoadStatus for SDT_TABLE_ID when its status is set to TRUE.
* @details This test uses TestTableLoadStatusHelper to set SDT table status to TRUE,
*          then verifies that ENGAPIDvbSimGetSITableLoadStatus returns TRUE.
* @param[in] SDT_TABLE_ID The SI table ID for SDT.
* @param[in] TRUE The initial load status to set for the table.
* @param[in] TRUE The expected load status to be retrieved.
* @return None.
**/
TEST_F(AppEngineDvbsimTest, GetSITableLoadStatus_SDT_Loaded_ReturnsTrue)
{
    TestTableLoadStatusHelper(SDT_TABLE_ID, (BOOLEAN)TRUE, (BOOLEAN)TRUE);
}

/**
* @test Case Number: 8
* @brief Test ENGAPIDvbSimGetSITableLoadStatus for SDT_TABLE_ID when its status is set to FALSE.
* @details This test uses TestTableLoadStatusHelper to set SDT table status to FALSE,
*          then verifies that ENGAPIDvbSimGetSITableLoadStatus returns FALSE.
* @param[in] SDT_TABLE_ID The SI table ID for SDT.
* @param[in] FALSE The initial load status to set for the table.
* @param[in] FALSE The expected load status to be retrieved.
* @return None.
**/
TEST_F(AppEngineDvbsimTest, GetSITableLoadStatus_SDT_NotLoaded_ReturnsFalse)
{
    TestTableLoadStatusHelper(SDT_TABLE_ID, (BOOLEAN)FALSE, (BOOLEAN)FALSE);
}

// --- Test cases for EIT_PF_TABLE_ID ---
/**
* @test Case Number: 9
* @brief Test ENGAPIDvbSimGetSITableLoadStatus for EIT_PF_TABLE_ID when its status is set to TRUE.
* @details This test uses TestTableLoadStatusHelper to set EIT P/F table status to TRUE,
*          then verifies that ENGAPIDvbSimGetSITableLoadStatus returns TRUE.
* @param[in] EIT_PF_TABLE_ID The SI table ID for EIT P/F.
* @param[in] TRUE The initial load status to set for the table.
* @param[in] TRUE The expected load status to be retrieved.
* @return None.
**/
TEST_F(AppEngineDvbsimTest, GetSITableLoadStatus_EITPF_Loaded_ReturnsTrue)
{
    TestTableLoadStatusHelper(EIT_PF_TABLE_ID, (BOOLEAN)TRUE, (BOOLEAN)TRUE);
}

/**
* @test Case Number: 10
* @brief Test ENGAPIDvbSimGetSITableLoadStatus for EIT_PF_TABLE_ID when its status is set to FALSE.
* @details This test uses TestTableLoadStatusHelper to set EIT P/F table status to FALSE,
*          then verifies that ENGAPIDvbSimGetSITableLoadStatus returns FALSE.
* @param[in] EIT_PF_TABLE_ID The SI table ID for EIT P/F.
* @param[in] FALSE The initial load status to set for the table.
* @param[in] FALSE The expected load status to be retrieved.
* @return None.
**/
TEST_F(AppEngineDvbsimTest, GetSITableLoadStatus_EITPF_NotLoaded_ReturnsFalse)
{
    TestTableLoadStatusHelper(EIT_PF_TABLE_ID, (BOOLEAN)FALSE, (BOOLEAN)FALSE);
}

// --- Test cases for EIT_SCH_TABLE_ID ---
/**
* @test Case Number: 11
* @brief Test ENGAPIDvbSimGetSITableLoadStatus for EIT_SCH_TABLE_ID when its status is set to TRUE.
* @details This test uses TestTableLoadStatusHelper to set EIT SCH table status to TRUE,
*          then verifies that ENGAPIDvbSimGetSITableLoadStatus returns TRUE.
* @param[in] EIT_SCH_TABLE_ID The SI table ID for EIT SCH.
* @param[in] TRUE The initial load status to set for the table.
* @param[in] TRUE The expected load status to be retrieved.
* @return None.
**/
TEST_F(AppEngineDvbsimTest, GetSITableLoadStatus_EITSCH_Loaded_ReturnsTrue)
{
    TestTableLoadStatusHelper(EIT_SCH_TABLE_ID, (BOOLEAN)TRUE, (BOOLEAN)TRUE);
}

/**
* @test Case Number: 12
* @brief Test ENGAPIDvbSimGetSITableLoadStatus for EIT_SCH_TABLE_ID when its status is set to FALSE.
* @details This test uses TestTableLoadStatusHelper to set EIT SCH table status to FALSE,
*          then verifies that ENGAPIDvbSimGetSITableLoadStatus returns FALSE.
* @param[in] EIT_SCH_TABLE_ID The SI table ID for EIT SCH.
* @param[in] FALSE The initial load status to set for the table.
* @param[in] FALSE The expected load status to be retrieved.
* @return None.
**/
TEST_F(AppEngineDvbsimTest, GetSITableLoadStatus_EITSCH_NotLoaded_ReturnsFalse)
{
    TestTableLoadStatusHelper(EIT_SCH_TABLE_ID, (BOOLEAN)FALSE, (BOOLEAN)FALSE);
}

// --- Test cases for EIT_REF_TABLE_ID ---
/**
* @test Case Number: 13
* @brief Test ENGAPIDvbSimGetSITableLoadStatus for EIT_REF_TABLE_ID when its status is set to TRUE.
* @details This test uses TestTableLoadStatusHelper to set EIT REF table status to TRUE,
*          then verifies that ENGAPIDvbSimGetSITableLoadStatus returns TRUE.
* @param[in] EIT_REF_TABLE_ID The SI table ID for EIT REF.
* @param[in] TRUE The initial load status to set for the table.
* @param[in] TRUE The expected load status to be retrieved.
* @return None.
**/
TEST_F(AppEngineDvbsimTest, GetSITableLoadStatus_EITREF_Loaded_ReturnsTrue)
{
    TestTableLoadStatusHelper(EIT_REF_TABLE_ID, (BOOLEAN)TRUE, (BOOLEAN)TRUE);
}

/**
* @test Case Number: 14
* @brief Test ENGAPIDvbSimGetSITableLoadStatus for EIT_REF_TABLE_ID when its status is set to FALSE.
* @details This test uses TestTableLoadStatusHelper to set EIT REF table status to FALSE,
*          then verifies that ENGAPIDvbSimGetSITableLoadStatus returns FALSE.
* @param[in] EIT_REF_TABLE_ID The SI table ID for EIT REF.
* @param[in] FALSE The initial load status to set for the table.
* @param[in] FALSE The expected load status to be retrieved.
* @return None.
**/
TEST_F(AppEngineDvbsimTest, GetSITableLoadStatus_EITREF_NotLoaded_ReturnsFalse)
{
    TestTableLoadStatusHelper(EIT_REF_TABLE_ID, (BOOLEAN)FALSE, (BOOLEAN)FALSE);
}

// --- Test cases for SDT_ALL_DUMMY_TABLE_ID ---
/**
* @test Case Number: 15
* @brief Test ENGAPIDvbSimGetSITableLoadStatus for SDT_ALL_DUMMY_TABLE_ID when its status is set to TRUE.
* @details This test uses TestTableLoadStatusHelper to set SDT ALL DUMMY table status to TRUE,
*          then verifies that ENGAPIDvbSimGetSITableLoadStatus returns TRUE.
* @param[in] SDT_ALL_DUMMY_TABLE_ID The SI table ID for SDT ALL DUMMY.
* @param[in] TRUE The initial load status to set for the table.
* @param[in] TRUE The expected load status to be retrieved.
* @return None.
**/
TEST_F(AppEngineDvbsimTest, GetSITableLoadStatus_SDTALL_Loaded_ReturnsTrue)
{
    TestTableLoadStatusHelper(SDT_ALL_DUMMY_TABLE_ID, (BOOLEAN)TRUE, (BOOLEAN)TRUE);
}

/**
* @test Case Number: 16
* @brief Test ENGAPIDvbSimGetSITableLoadStatus for SDT_ALL_DUMMY_TABLE_ID when its status is set to FALSE.
* @details This test uses TestTableLoadStatusHelper to set SDT ALL DUMMY table status to FALSE,
*          then verifies that ENGAPIDvbSimGetSITableLoadStatus returns FALSE.
* @param[in] SDT_ALL_DUMMY_TABLE_ID The SI table ID for SDT ALL DUMMY.
* @param[in] FALSE The initial load status to set for the table.
* @param[in] FALSE The expected load status to be retrieved.
* @return None.
**/
TEST_F(AppEngineDvbsimTest, GetSITableLoadStatus_SDTALL_NotLoaded_ReturnsFalse)
{
    TestTableLoadStatusHelper(SDT_ALL_DUMMY_TABLE_ID, (BOOLEAN)FALSE, (BOOLEAN)FALSE);
}