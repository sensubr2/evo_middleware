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
#include "owrparserMock.h"

namespace {
class AppEngineDvbsimMocks : public ::testing::NiceMock<AppEngine_dvbsimMock>,
                             public ::testing::NiceMock<AppEngine_OwrParserMock>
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

/**************************************************************************************************
* Unit Test functions for DVBSIM_GetFilteredCategoryServiceList function
*
* DVBSIM_GetFilteredCategoryServiceList:
*       This function retrieves a filtered list of services based on a specified category.
*       It sets the number of services to be retrieved based on the filter mask.
**************************************************************************************************/

/**
* @test Case Number: 17
* @brief: Test DVBSIM_GetFilteredCategoryServiceList when the user criteria mask is set.
* @details: This test verifies that `sdbm_filtered_list.num_services` is set from `srv_filter->num_required_serv`
*           when the DVB_SERVICE_FILTER_MASK_USER_CRITERIA mask is present. It also verifies that the `num_services`
*           returned by the SDBM API (which can be less than or equal to the requested number) is correctly
*           propagated to the output list.
* @note: This test will fail if run after another positive test for this function, due to a static 'in_use' flag
*        not being reset. It is recommended to run positive tests in isolation.
* @param[in]    srv_filter - Filter with DVB_SERVICE_FILTER_MASK_USER_CRITERIA set.
* @param[in]    category_serv_list - Pointer to store the output list.
* @param[in]    criteria - Sorting criteria.
* @return       None
**/
TEST_F(AppEngineDvbsimTest, positive_GetFilteredCategoryServiceList_UserCriteriaMaskSet)
{
    STATUS result = ERROR;
    FILTERED_CATEGORY_SERVICE_LIST *category_serv_list = nullptr;
    EPG_SERVICE_LIST_FILTER srv_filter = {};
    LIST_SORT_CRITERIA criteria = {};
    const USHORT required_services = 100;
    const USHORT services_found = 50; // Simulate finding fewer services than requested
    USHORT captured_num_services = 0;

    srv_filter.filter_mask = DVB_SERVICE_FILTER_MASK_USER_CRITERIA;
    srv_filter.num_required_serv = required_services;

    // Expect SDBM_API_CreateFilteredList to be called with num_services from the filter
    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), SDBM_API_CreateFilteredList(
        testing::_,
        testing::Pointee(testing::Field(&SDBM_FILTERED_LIST::num_services, testing::Eq(required_services))),
        testing::_, testing::_, testing::Eq(SDBM_BATDB)))
        .Times(1)
        .WillOnce(testing::Invoke([&](SDBM_CLIENT_HANDLE, SDBM_FILTERED_LIST *list, EPG_SERVICE_LIST_FILTER *, LIST_SORT_CRITERIA *, SDBM_DB_TYPE db_type) {
            EXPECT_EQ(SDBM_BATDB, db_type); // Validate db_type is SDBM_BATDB
            captured_num_services = list->num_services;
            list->num_services = services_found; // Simulate SDBM found 'services_found' services
            return OK;
        }));

    // Action
    result = DVBSIM_GetFilteredCategoryServiceList(&srv_filter, &category_serv_list, &criteria);

    // Assertions
    EXPECT_EQ(OK, result);
    ASSERT_NE(nullptr, category_serv_list);
    // Validate that num_services passed to SDBM_API_CreateFilteredList matches required_services
    EXPECT_EQ(required_services, captured_num_services);
    // Validate that output list gets the value returned by SDBM API
    EXPECT_EQ(services_found, category_serv_list->num_services);
    EXPECT_EQ(srv_filter.filter_mask, category_serv_list->service_filter.filter_mask);
    category_serv_list->in_use = FALSE; // Reset in_use flag to avoid interference with other tests
}

/**
* @test Case Number: 18
* @brief: Test DVBSIM_GetFilteredCategoryServiceList when the user criteria mask is NOT set.
* @details: This test verifies that sdbm_filtered_list.num_services is set to EPGE_DVBSIM_MAX_NUM_SERVICES
*           when the user criteria mask is not present. It also simulates the SDBM API returning a
*           different number of services than requested.
* @param[in]    srv_filter - Filter without DVB_SERVICE_FILTER_MASK_USER_CRITERIA set.
* @param[in]    category_serv_list - Pointer to store the output list.
* @param[in]    criteria - Sorting criteria.
* @return       None
**/
TEST_F(AppEngineDvbsimTest, positive_GetFilteredCategoryServiceList_UserCriteriaMaskNotSet)
{
    STATUS result = ERROR;
    FILTERED_CATEGORY_SERVICE_LIST *category_serv_list = nullptr;
    EPG_SERVICE_LIST_FILTER srv_filter = {};
    LIST_SORT_CRITERIA criteria = {};
    const USHORT services_found = 150;
    USHORT captured_num_services = 0;

    srv_filter.filter_mask = DVB_SERVICE_FILTER_MASK_NONE; // Ensure the mask is not set

    // Expect SDBM_API_CreateFilteredList to be called with the default max services
    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(), SDBM_API_CreateFilteredList(
        testing::_,
        testing::Pointee(testing::Field(&SDBM_FILTERED_LIST::num_services, testing::Eq(EPGE_DVBSIM_MAX_NUM_SERVICES))),
        testing::_, testing::_, testing::Eq(SDBM_BATDB)))
        .Times(1)
        .WillOnce(testing::Invoke([&](SDBM_CLIENT_HANDLE, SDBM_FILTERED_LIST *list, EPG_SERVICE_LIST_FILTER *, LIST_SORT_CRITERIA *, SDBM_DB_TYPE db_type) {
            EXPECT_EQ(SDBM_BATDB, db_type); // Validate db_type is SDBM_BATDB
            captured_num_services = list->num_services;
            list->num_services = services_found; // Simulate SDBM found 'services_found' services
            return OK;
        }));

    // Action
    result = DVBSIM_GetFilteredCategoryServiceList(&srv_filter, &category_serv_list, &criteria);

    // Assertions
    EXPECT_EQ(OK, result);
    ASSERT_NE(nullptr, category_serv_list);
    // Validate that num_services passed to SDBM_API_CreateFilteredList matches EPGE_DVBSIM_MAX_NUM_SERVICES
    EXPECT_EQ(EPGE_DVBSIM_MAX_NUM_SERVICES, captured_num_services);
    // Validate that output list gets the value returned by SDBM API
    EXPECT_EQ(services_found, category_serv_list->num_services);
    EXPECT_EQ(srv_filter.filter_mask, category_serv_list->service_filter.filter_mask);
    category_serv_list->in_use = FALSE; // Reset in_use flag to avoid interference with other tests
}

/**************************************************************************************************
* Unit Test functions for DVBSIM_Handler with AP_EV_SDBM_NIT_UPDATED event
*
* DVBSIM_Handler (AP_EV_SDBM_NIT_UPDATED case):
*       When a new NIT sub-table is received, the handler processes the NIT via
*       ProcessNewNIT(), calls TRANSPORTSTREAM_HandleNewNIT(), STORAGE_HandleNewNit(),
*       and (when ENABLE_FP_MONITORING is defined) calls
*       FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, NULL) to notify the
*       FP monitoring module. The handler always returns STATUS_CONTINUE.
**************************************************************************************************/

/**
* @test Case Number: 19
* @brief: DVBSIM_Handler with AP_EV_SDBM_NIT_UPDATED calls FPMONITOR_HandleEvent
*         once with FP_MONITOR_EVENT_NIT_RECEIVED and returns STATUS_CONTINUE on success.
* @details: Verify that when DVBSIM_Handler receives AP_EV_SDBM_NIT_UPDATED and
*           FPMONITOR_HandleEvent returns OK, the mock is called exactly once with
*           event=FP_MONITOR_EVENT_NIT_RECEIVED and payload=NULL, and the handler
*           returns STATUS_CONTINUE. NiceMock provides safe defaults for all other
*           dependencies (e.g. ProcessNewNIT sub-calls).
* @param[in]    :  event  = AP_EV_SDBM_NIT_UPDATED
* @param[in]    :  payload = zero-initialised PL_APP_NEW_NIT_SUB_TABLE
* @return       :  STATUS_CONTINUE
**/
TEST_F(AppEngineDvbsimTest,
    DVBSIM_Handler_NitUpdated_FPMonitorCalledOnce_TestPositive)
{
    PL_APP_NEW_NIT_SUB_TABLE payload = {};
    STATUS result = ERROR;

    /* Expect FPMONITOR_HandleEvent to be called exactly once with NIT_RECEIVED event and return OK */
    EXPECT_CALL(
        GetInstance<AppEngine_dvbsimMock>(),
        FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, nullptr))
        .Times(1)
        .WillOnce(Return(OK));

    /* Act */
    result = DVBSIM_Handler(AP_EV_SDBM_NIT_UPDATED,
                            static_cast<void *>(&payload));

    /* Assert */
    EXPECT_EQ(STATUS_CONTINUE, result);
}

/**
* @test Case Number: 20
* @brief: DVBSIM_Handler with AP_EV_SDBM_NIT_UPDATED returns STATUS_CONTINUE even
*         when FPMONITOR_HandleEvent returns ERROR.
* @details: Verify that when DVBSIM_Handler receives AP_EV_SDBM_NIT_UPDATED and
*           FPMONITOR_HandleEvent returns ERROR, the handler still returns
*           STATUS_CONTINUE because the return value of FPMONITOR_HandleEvent
*           is not checked in the source (called in void context).
* @param[in]    :  event  = AP_EV_SDBM_NIT_UPDATED
* @param[in]    :  payload = zero-initialised PL_APP_NEW_NIT_SUB_TABLE
* @return       :  STATUS_CONTINUE
**/
TEST_F(AppEngineDvbsimTest,
    DVBSIM_Handler_NitUpdated_FPMonitorReturnsError_HandlerStillOk_TestNegative)
{
    PL_APP_NEW_NIT_SUB_TABLE payload = {};
    STATUS result = OK;

    /* Expect FPMONITOR_HandleEvent to be called exactly once with NIT_RECEIVED event and return ERROR */
    EXPECT_CALL(
        GetInstance<AppEngine_dvbsimMock>(),
        FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, nullptr))
        .Times(1)
        .WillOnce(Return(ERROR));

    /* Act */
    result = DVBSIM_Handler(AP_EV_SDBM_NIT_UPDATED,
                            static_cast<void *>(&payload));

    /* Assert: handler return is independent of FPMONITOR result */
    EXPECT_EQ(STATUS_CONTINUE, result);
}
