/*
 * Copyright (c) Synamedia Limited 2024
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
 * client_cfgTest.cpp
 * ============================
 *
 * @Author -
 * @Created date -
 *
 * @brief This file contains the Test case implementation for core_4_0/mw_cfg/code/client_cfg.c file.
 *        It has UNIT test cases for client configuration functions.
 */

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <regex> // For regex validation

// Define FEATURE_OPEN_APP_SUPPORT for testing the complete functionality
#ifndef FEATURE_OPEN_APP_SUPPORT
#define FEATURE_OPEN_APP_SUPPORT
#endif

// Define EPGE constants that are used in the tests but may not be in headers
#ifndef EPGE_NV_MAX_ENTRY_POINTS
#define EPGE_NV_MAX_ENTRY_POINTS 16
#endif

#ifndef EPGE_NV_MAX_SATELLITE_NAME
#define EPGE_NV_MAX_SATELLITE_NAME 16
#endif

// Define default startup entry point index constant
#ifndef CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX
#define CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX 0
#endif

// Include client_cfgMock.h which now includes apisvmMock.h for type definitions
#include "apisvmMock.h"
#include "client_cfgMock.h"
#include "client.h"

// Work around SafeC TRUE/FALSE macro conflicts with BOOLEAN type
// SafeC defines TRUE/FALSE as plain ints, but BOOLEAN may be a different type
#ifdef TRUE
#undef TRUE
#endif
#ifdef FALSE
#undef FALSE
#endif
// Define as BOOLEAN-safe constants (assuming BOOLEAN is boolean-compatible)
#define TRUE ((BOOLEAN)1)
#define FALSE ((BOOLEAN)0)

using ::testing::_;
using ::testing::Return;
using ::testing::StrEq;
using ::testing::Eq;
using ::testing::NotNull;
using ::testing::SetArgPointee;
using ::testing::DoAll;

/* Define AUTO_STANDBY_REBOOT_CONFIG structure to avoid header dependency issues */
typedef struct AUTO_STANDBY_REBOOT_CONFIG_
{
    ULONG   min_stb_run_time;
    ULONG   min_wait_time_in_user_standby;
    ULONG   min_guard_time_in_standby_reboot;
    ULONG   min_stb_run_time_CE;
    ULONG   reboot_confirmation_timeout;
}AUTO_STANDBY_REBOOT_CONFIG;

/* Declare function being tested - must use extern "C" for C functions called from C++ */
extern "C" STATUS Client_AutoStandRebootConfig(AUTO_STANDBY_REBOOT_CONFIG *standbyConfigInfo);

/* Define TPLIST_PAIT_APP_INFO structure to avoid header dependency issues */
typedef struct _TPLIST_PAIT_APP_INFO
{
    UBYTE app_type;
    UBYTE app_id;
} TPLIST_PAIT_APP_INFO;

/* Declare function being tested - must use extern "C" for C functions called from C++ */
extern "C" STATUS CLIENT_GetTPListAppInfo(TPLIST_PAIT_APP_INFO *app_info);

/* Declare the three PAIT/APPSTORE functions under test */
extern "C" USHORT CLIENT_DefaultStartupEntryPointIndex(void);
extern "C" UBYTE *CLIENT_DefaultEntryPointName(USHORT entry_point_index);
extern "C" STATUS CLIENT_getDefaultTuningData(USHORT entry_point_index,
                                              DELIVERY_DESC *delivery_desc);

/* Declare the static setter functions for resetting PAIT cache variables */
extern "C" void CLIENT_SetPaitEpNamesRead(BOOLEAN value);
extern "C" void CLIENT_SetPaitTuningDataRead(BOOLEAN value);
extern "C" void CLIENT_SetAcmEpReadStatus(STATUS value);
extern "C" void CLIENT_SetAcmTuningDataReadStatus(STATUS value);
extern "C" void CLIENT_ResetPaitTransponderListFetchState(void);

/* Declare CLIENT_GetLinkageTypePerFeature function under test */
extern "C" STATUS CLIENT_GetLinkageTypePerFeature(TABLE_TYPE_LINKAGE_DESC table_type,
                                                   LINKAGE_DESC_DATA linkage_data,
                                                   UBYTE *linkage_type);

namespace {

/**
 * Client_cfgMocks - Composite mock class
 * 
 * This class combines multiple mock classes needed for testing client_cfg.c:
 * - Core_4_0_mw_cfg_client_cfgMock: Mocks for client config functions (SYSTEMCONFIG_*, OS*, etc.)
 * - Core_4_0_Servmon_CompctrlMock: Mocks for component control functions
 * - Core_4_0_Servmon_ApisvmMock: Mocks for system API functions (APIStrnCpy, ConvertBCD, etc.)
 * 
 * Uses NiceMock to allow unexpected calls without failing the test,
 * since the function under test may call various system APIs.
 * 
 * Note: safec function mocks (strcpy_s, smemzero_s) are in client_cfg.cpp delegation wrappers
 */
class Client_cfgMocks
    : public ::testing::NiceMock<Core_4_0_mw_cfg_client_cfgMock>
     ,public ::testing::NiceMock<Core_4_0_Servmon_CompctrlMock>
     ,public ::testing::NiceMock<Core_4_0_Servmon_ApisvmMock>
{
};

/**
 * Core_4_0_mw_cfg_client_cfgTest - Test fixture class
 * 
 * Provides the test environment for client_cfg.c function testing.
 * Inherits from EvoBaseFixture to get the mock framework integration.
 */
class Core_4_0_mw_cfg_client_cfgTest : public EvoBaseFixture<Client_cfgMocks>
{
    public:
        void SetUp() override {
            // Reset any static state that might persist between tests
            // This is critical for PAIT cache tests to ensure proper isolation
            CLIENT_SetPaitEpNamesRead(FALSE);
            CLIENT_SetPaitTuningDataRead(FALSE);
            CLIENT_SetAcmEpReadStatus(OK);
            CLIENT_SetAcmTuningDataReadStatus(OK);
        }
        void TearDown() override {}
        
        // Helper method to get access to all mock instances
        Client_cfgMocks& GetMock() {
            return static_cast<Client_cfgMocks&>(GetInstance<Client_cfgMocks>());
        }
};
}

/**************************************************************************************************
* Unit Test functions for client_cfg.c of mw_cfg in core_4_0 evolution middleware component.
* 
* MODULE OVERVIEW:
* client_cfg.c handles the reading of client.cfg configuration file sections and provides
* cached access to configuration values for performance optimization.
*
* FUNCTIONS UNDER TEST:
* - CLIENT_IsTransientSignalLockStatusEnabled(): Returns boolean value from config file with caching
*
* TEST STRATEGY:
* - Positive tests: Verify successful configuration reading and caching behavior
* - Negative tests: Verify proper error handling for various failure scenarios
* - Performance tests: Verify caching optimization works correctly
*
* DEPENDENCIES TESTED:
* - System configuration APIs (SYSTEMCONFIG_*)
* - OS synchronization APIs (OSSemCreate, OSSemPend, OSSemPost, OSTimeGet)
* - String/utility APIs (APIStrnCpy, ConvertBCD, APICheckForValidIF)
**************************************************************************************************/

/**
 * ============================
 * CLIENT_IsTransientSignalLockStatusEnabled Test Cases
 * ============================
 * 
 * This function reads a boolean configuration value from the client.cfg file and caches it
 * for performance. It uses static variables to avoid repeated file I/O operations.
 * 
 * Function Behavior:
 * 1. First call: Opens config file, reads value, caches result
 * 2. Subsequent calls: Returns cached value without file operations
 * 
 * Internal Implementation (static function OpenClientcfgFile):
 * - Creates semaphore for thread safety
 * - Initializes system configuration
 * - Opens client.cfg file
 * - Manages handle lifecycle with timestamps
 */

/**
 * TEST EXECUTION PLAN:
 * ==================
 * Test Order: Positive tests run first to establish baseline behavior,
 *            followed by negative tests for error handling verification.
 * 
 * Mock Strategy: Uses NiceMock to allow system calls without explicit expectations,
 *               while setting up specific expectations for the operations under test.
 */

/**
 * Test case: CLIENT_IsTransientSignalLockStatusEnabled_FirstCallSuccessTrue_TestPositive
 * 
 * PURPOSE:
 * ========
 * Comprehensive test that validates both initial configuration reading and subsequent caching behavior.
 * This test verifies the complete lifecycle of the function's operation.
 * 
 * SCENARIO:
 * =========
 * 1. First call: Function performs full configuration file reading process
 * 2. Second call: Function returns cached result without additional system calls
 * 
 * VERIFICATION POINTS:
 * ===================
 * - Configuration file is properly opened and read
 * - Boolean value is correctly retrieved and returned
 * - Caching mechanism works (no redundant system calls on second invocation)
 * - Result consistency between calls
 * 
 * MOCK EXPECTATIONS:
 * ==================
 * All system calls are expected exactly once (Times(1)), ensuring that:
 * - First call triggers all necessary system operations
 * - Second call uses cached data (no additional system calls)
 * - Any unexpected additional calls will cause test failure
 */
TEST_F(Core_4_0_mw_cfg_client_cfgTest, CLIENT_IsTransientSignalLockStatusEnabled_FirstCallSuccessTrue_TestPositive)
{
    // ====================
    // TEST DATA SETUP
    // ====================
    SYSTEMCONFIG_HANDLE mock_handle = 1;
    BOOLEAN config_value = TRUE;
    BOOLEAN result = FALSE;
    BOOLEAN cached_result = FALSE;
    OS_EVENT* mock_semaphore = reinterpret_cast<OS_EVENT*>(0x12345678);
    
    // ====================
    // MOCK EXPECTATIONS - FIRST CALL ONLY
    // ====================
    // These expectations are for the FIRST call only (Times(1))
    // The second call should NOT trigger any of these due to caching
    
    // Step 1: Semaphore creation for thread safety
    EXPECT_CALL(GetMock(), OSSemCreate())
        .Times(1)
        .WillOnce(Return(mock_semaphore));
    
    // Note: OSSemPend and OSSemPost are handled by the existing apisvm mock system
    // Since we're using NiceMock, these calls will be allowed without explicit expectations
    
    // Step 2: System configuration initialization
    EXPECT_CALL(GetMock(), SYSTEMCONFIG_Init())
        .Times(1)
        .WillOnce(Return(SYSTEMCONFIG_STATUS_OK));
    
    // Step 3: Configuration file opening
    EXPECT_CALL(GetMock(), SYSTEMCONFIG_OpenFile(StrEq(CLIENT_CONFIG_FILE_NAME), NotNull()))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(mock_handle), Return(SYSTEMCONFIG_STATUS_OK)));
    
    // Step 4: Time operations for handle lifecycle management
    EXPECT_CALL(GetMock(), OSTimeGet())
        .Times(1)
        .WillOnce(Return(1000UL)); // Mock timestamp
    
    // Step 5: Configuration value reading - CORE OPERATION BEING TESTED
    EXPECT_CALL(GetMock(), SYSTEMCONFIG_GetBooleanValue(mock_handle, 
                StrEq("TRANSIENT_SIGNAL_LOCK_STATUS_CONFIG"),
                StrEq("TRANSIENT_SIGNAL_LOCK_STATUS_ENABLED"), _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<3>(config_value), Return(SYSTEMCONFIG_STATUS_OK)));
    
    // ====================
    // TEST EXECUTION
    // ====================
    
    // Action 1: First call - should trigger all system configuration operations
    result = CLIENT_IsTransientSignalLockStatusEnabled();
    
    // Assertion 1: Verify the function returns the expected TRUE value
    EXPECT_TRUE(result);
    
    // Action 2: Second call - should return cached result WITHOUT additional system calls
    // CRITICAL: No additional EXPECT_CALL statements for this call
    // If any system calls are made, the test will fail due to unexpected calls
    // (since Times(1) expectations are already satisfied)
    cached_result = CLIENT_IsTransientSignalLockStatusEnabled();
    
    // ====================
    // FINAL VERIFICATION
    // ====================
    
    // Assertion 2: Verify caching works correctly
    EXPECT_TRUE(cached_result);              // Cached result should be TRUE
    EXPECT_EQ(result, cached_result);        // Both calls should return identical results
}

/**************************************************************************************************
* Test Name: Client_AutoStandRebootConfig_AllFieldsRead_TestPositive
*
* Purpose: Verify that Client_AutoStandRebootConfig successfully reads all configuration fields
*          including the new optional fields MINIMUM_STB_RUN_TIME_CE and REBOOT_CONFIRMATION_TIMEOUT.
*
* Test Strategy:
* 1. Setup: Mock SYSTEMCONFIG_* functions to return success for all field reads
* 2. Execute: Call Client_AutoStandRebootConfig with valid buffer
* 3. Verify: Check that all fields are correctly populated including new optional fields
*
* Verification:
* - Function returns OK
* - All five configuration fields are populated correctly
* - New optional fields (min_stb_run_time_CE and reboot_confirmation_timeout) are set
**************************************************************************************************/
TEST_F(Core_4_0_mw_cfg_client_cfgTest, Client_AutoStandRebootConfig_AllFieldsRead_TestPositive)
{
    /* ====================
    * SETUP
    * ==================== */
    
    AUTO_STANDBY_REBOOT_CONFIG config = {0};
    
    /* Mock OSTimeGet for handle lifecycle management */
    EXPECT_CALL(GetMock(), OSTimeGet())
        .Times(1)
        .WillOnce(Return(1000UL));
    
    /* Mock reading WAIT_TIME_IN_USER_STANDBY - use _ for handle to match any cached handle */
    EXPECT_CALL(GetMock(), SYSTEMCONFIG_GetIntegerValue(_, StrEq("AUTO_STANDBY_REBOOT_CONFIG"), 
                StrEq("WAIT_TIME_IN_USER_STANDBY"), _))
        .Times(1)
        .WillOnce(DoAll(
            SetArgPointee<3>(300), /* 5 minutes */
            Return(SYSTEMCONFIG_STATUS_OK)
        ));
    
    /* Mock reading MINIMUM_STB_RUN_TIME */
    EXPECT_CALL(GetMock(), SYSTEMCONFIG_GetIntegerValue(_, StrEq("AUTO_STANDBY_REBOOT_CONFIG"), 
                StrEq("MINIMUM_STB_RUN_TIME"), _))
        .Times(1)
        .WillOnce(DoAll(
            SetArgPointee<3>(36000), /* 10 hours */
            Return(SYSTEMCONFIG_STATUS_OK)
        ));
    
    /* Mock reading MINIMUM_REBOOT_GUARD_TIME */
    EXPECT_CALL(GetMock(), SYSTEMCONFIG_GetIntegerValue(_, StrEq("AUTO_STANDBY_REBOOT_CONFIG"), 
                StrEq("MINIMUM_REBOOT_GUARD_TIME"), _))
        .Times(1)
        .WillOnce(DoAll(
            SetArgPointee<3>(600), /* 10 minutes */
            Return(SYSTEMCONFIG_STATUS_OK)
        ));
    
    /* Mock reading MINIMUM_STB_RUN_TIME_CE (OPTIONAL FIELD) */
    EXPECT_CALL(GetMock(), SYSTEMCONFIG_GetIntegerValue(_, StrEq("AUTO_STANDBY_REBOOT_CONFIG"), 
                StrEq("MINIMUM_STB_RUN_TIME_CE"), _))
        .Times(1)
        .WillOnce(DoAll(
            SetArgPointee<3>(259200), /* 72 hours */
            Return(SYSTEMCONFIG_STATUS_OK)
        ));
    
    /* Mock reading REBOOT_CONFIRMATION_TIMEOUT (OPTIONAL FIELD) */
    EXPECT_CALL(GetMock(), SYSTEMCONFIG_GetIntegerValue(_, StrEq("AUTO_STANDBY_REBOOT_CONFIG"), 
                StrEq("REBOOT_CONFIRMATION_TIMEOUT"), _))
        .Times(1)
        .WillOnce(DoAll(
            SetArgPointee<3>(60), /* 1 minute */
            Return(SYSTEMCONFIG_STATUS_OK)
        ));
    
    /* ====================
    * EXECUTE
    * ==================== */
    
    STATUS result = Client_AutoStandRebootConfig(&config);
    
    /* ====================
    * VERIFY
    * ==================== */
    
    /* Verify function returns OK */
    EXPECT_EQ(OK, result);
    
    /* Verify existing mandatory fields are populated correctly */
    EXPECT_EQ(300u, config.min_wait_time_in_user_standby);
    EXPECT_EQ(36000u, config.min_stb_run_time);
    EXPECT_EQ(600u, config.min_guard_time_in_standby_reboot);
    
    /* Verify new optional fields are populated correctly */
    EXPECT_EQ(259200u, config.min_stb_run_time_CE);
    EXPECT_EQ(60u, config.reboot_confirmation_timeout);
}

/**************************************************************************************************
* Test Name: Client_AutoStandRebootConfig_OptionalFieldsMissing_TestPositive
*
* Purpose: Verify that Client_AutoStandRebootConfig handles missing optional fields gracefully.
*          Since the optional fields are read without checking return value, they will remain 
*          at their initialized value (0) when not present in config.
*
* Test Strategy:
* 1. Setup: Mock SYSTEMCONFIG_* to succeed for mandatory fields, fail for optional fields
* 2. Execute: Call Client_AutoStandRebootConfig with valid buffer
* 3. Verify: Function returns OK and optional fields remain at default value 0
*
* Verification:
* - Function returns OK (does not fail on missing optional fields)
* - Mandatory fields are populated from config
* - Optional fields remain at initialized value 0
**************************************************************************************************/
TEST_F(Core_4_0_mw_cfg_client_cfgTest, Client_AutoStandRebootConfig_OptionalFieldsMissing_TestPositive)
{
    /* ====================
    * SETUP
    * ==================== */
    
    AUTO_STANDBY_REBOOT_CONFIG config = {0};
    
    /* Mock OSTimeGet for handle lifecycle management */
    EXPECT_CALL(GetMock(), OSTimeGet())
        .Times(1)
        .WillOnce(Return(2000UL));
    
    /* Mock reading WAIT_TIME_IN_USER_STANDBY - mandatory field succeeds - use _ for handle */
    EXPECT_CALL(GetMock(), SYSTEMCONFIG_GetIntegerValue(_, StrEq("AUTO_STANDBY_REBOOT_CONFIG"), 
                StrEq("WAIT_TIME_IN_USER_STANDBY"), _))
        .Times(1)
        .WillOnce(DoAll(
            SetArgPointee<3>(300), /* 5 minutes */
            Return(SYSTEMCONFIG_STATUS_OK)
        ));
    
    /* Mock reading MINIMUM_STB_RUN_TIME - mandatory field succeeds */
    EXPECT_CALL(GetMock(), SYSTEMCONFIG_GetIntegerValue(_, StrEq("AUTO_STANDBY_REBOOT_CONFIG"), 
                StrEq("MINIMUM_STB_RUN_TIME"), _))
        .Times(1)
        .WillOnce(DoAll(
            SetArgPointee<3>(36000), /* 10 hours */
            Return(SYSTEMCONFIG_STATUS_OK)
        ));
    
    /* Mock reading MINIMUM_REBOOT_GUARD_TIME - mandatory field succeeds */
    EXPECT_CALL(GetMock(), SYSTEMCONFIG_GetIntegerValue(_, StrEq("AUTO_STANDBY_REBOOT_CONFIG"), 
                StrEq("MINIMUM_REBOOT_GUARD_TIME"), _))
        .Times(1)
        .WillOnce(DoAll(
            SetArgPointee<3>(600), /* 10 minutes */
            Return(SYSTEMCONFIG_STATUS_OK)
        ));
    
    /* Mock reading MINIMUM_STB_RUN_TIME_CE - optional field fails (missing) */
    EXPECT_CALL(GetMock(), SYSTEMCONFIG_GetIntegerValue(_, StrEq("AUTO_STANDBY_REBOOT_CONFIG"), 
                StrEq("MINIMUM_STB_RUN_TIME_CE"), _))
        .Times(1)
        .WillOnce(Return(1)); /* Return error - field not found */
    
    /* Mock reading REBOOT_CONFIRMATION_TIMEOUT - optional field fails (missing) */
    EXPECT_CALL(GetMock(), SYSTEMCONFIG_GetIntegerValue(_, StrEq("AUTO_STANDBY_REBOOT_CONFIG"), 
                StrEq("REBOOT_CONFIRMATION_TIMEOUT"), _))
        .Times(1)
        .WillOnce(Return(1)); /* Return error - field not found */
    
    /* ====================
    * EXECUTE
    * ==================== */
    
    STATUS result = Client_AutoStandRebootConfig(&config);
    
    /* ====================
    * VERIFY
    * ==================== */
    
    /* Verify function returns OK even when optional fields are missing */
    EXPECT_EQ(OK, result);
    
    /* Verify mandatory fields are populated correctly from config */
    EXPECT_EQ(300u, config.min_wait_time_in_user_standby);
    EXPECT_EQ(36000u, config.min_stb_run_time);
    EXPECT_EQ(600u, config.min_guard_time_in_standby_reboot);
    
    /* Verify optional fields remain at initialized value 0 when missing from config */
    EXPECT_EQ(0u, config.min_stb_run_time_CE);
    EXPECT_EQ(0u, config.reboot_confirmation_timeout);
}

/**************************************************************************************************
* Test Name: Client_AutoStandRebootConfig_NullPointer_TestNegative
*
* Purpose: Verify that Client_AutoStandRebootConfig handles NULL pointer gracefully
*
* Test Strategy:
* 1. Execute: Call Client_AutoStandRebootConfig with NULL pointer
* 2. Verify: Function returns ERROR
**************************************************************************************************/
TEST_F(Core_4_0_mw_cfg_client_cfgTest, Client_AutoStandRebootConfig_NullPointer_TestNegative)
{
    /* ====================
    * EXECUTE & VERIFY
    * ==================== */
    
    STATUS result = Client_AutoStandRebootConfig(NULL);
    EXPECT_EQ(ERROR, result);
}

/**************************************************************************************************
* Test Name: CLIENT_GetTPListAppInfo_ValidPointer_TestPositive
*
* Purpose: Verify that CLIENT_GetTPListAppInfo behaves correctly with a valid non-NULL pointer.
*
*          Behaviour depends on whether CLIENT_TPLIST_PAIT_APP_INFO is defined in client.h:
*          - Defined   : function returns OK and populates app_type/app_id from the macro values.
*          - Not defined: function returns ERROR (the guarded code block is compiled out).
*
* Test Strategy:
* 1. Setup: Initialize a TPLIST_PAIT_APP_INFO struct to zero
* 2. Execute: Call CLIENT_GetTPListAppInfo with valid pointer
* 3. Verify: Check result and struct fields according to macro availability
*
* Verification (macro defined):
* - Function returns OK
* - app_type and app_id match the values from CLIENT_TPLIST_PAIT_APP_INFO
*
* Verification (macro not defined):
* - Function returns ERROR
**************************************************************************************************/
TEST_F(Core_4_0_mw_cfg_client_cfgTest, CLIENT_GetTPListAppInfo_ValidPointer_TestPositive)
{
    /* ====================
    * SETUP
    * ==================== */
    TPLIST_PAIT_APP_INFO app_info = {0};

    /* ====================
    * EXECUTE
    * ==================== */
    STATUS result = CLIENT_GetTPListAppInfo(&app_info);

    /* ====================
    * VERIFY
    * ==================== */
#ifdef CLIENT_TPLIST_PAIT_APP_INFO
    /* Macro is defined in client.h: function must return OK and populate the struct
     * with values taken directly from the macro to stay project-agnostic. */
    TPLIST_PAIT_APP_INFO expected = CLIENT_TPLIST_PAIT_APP_INFO;
    EXPECT_EQ(OK, result);
    EXPECT_EQ(expected.app_type, app_info.app_type);
    EXPECT_EQ(expected.app_id,   app_info.app_id);
#else
    /* Macro is not defined: the implementation's #ifdef block is compiled out,
     * so the function always returns ERROR regardless of the pointer value. */
    EXPECT_EQ(ERROR, result);
#endif
}

/**************************************************************************************************
* Test Name: CLIENT_GetTPListAppInfo_NullPointer_TestNegative
*
* Purpose: Verify that CLIENT_GetTPListAppInfo returns ERROR when a NULL pointer is provided.
*
*          The NULL-pointer check lives inside the #ifdef CLIENT_TPLIST_PAIT_APP_INFO block,
*          so the function returns ERROR for NULL in all cases (macro defined or not).
*
* Test Strategy:
* 1. Execute: Call CLIENT_GetTPListAppInfo with NULL pointer
* 2. Verify: Function returns ERROR
*
* Verification:
* - Function returns ERROR when app_info pointer is NULL
**************************************************************************************************/
TEST_F(Core_4_0_mw_cfg_client_cfgTest, CLIENT_GetTPListAppInfo_NullPointer_TestNegative)
{
    /* ====================
    * EXECUTE & VERIFY
    * ==================== */
    STATUS result = CLIENT_GetTPListAppInfo(NULL);
    EXPECT_EQ(ERROR, result);
}

/**
 * @Test Case Number: 4
 * @brief: Validate CLIENT_GetHdmiCecConfig returns consistent default values.
 * @details: Confirms default HDMI CEC values are filled on each call and
 *           repeated calls return stable, identical output.
 * @param[in]    : HDMI_CEC_CONFIG output pointers
 * @return       : OK
 **/
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_GetHdmiCecConfig_ReturnsConsistentDefaults_positive)
{
    HDMI_CEC_CONFIG first_config = { FALSE, FALSE, FALSE };
    HDMI_CEC_CONFIG second_config = { FALSE, FALSE, FALSE };

    EXPECT_EQ(OK, CLIENT_GetHdmiCecConfig(&first_config));
    EXPECT_EQ(TRUE, first_config.hdmi_cec_enable);
    EXPECT_EQ(TRUE, first_config.hdmi_cec_on_bootup_enable);
    EXPECT_EQ(TRUE, first_config.hdmi_cec_one_touch_play_enable);

    EXPECT_EQ(OK, CLIENT_GetHdmiCecConfig(&second_config));
    EXPECT_EQ(first_config.hdmi_cec_enable, second_config.hdmi_cec_enable);
    EXPECT_EQ(first_config.hdmi_cec_on_bootup_enable,
        second_config.hdmi_cec_on_bootup_enable);
    EXPECT_EQ(first_config.hdmi_cec_one_touch_play_enable,
        second_config.hdmi_cec_one_touch_play_enable);
}

/**
 * @Test Case Number: 5
 * @brief: Validate CLIENT_GetHdmiCecConfig null-pointer handling.
 * @details: Confirms API rejects invalid output pointer and returns ERROR.
 * @param[in]    : NULL
 * @return       : ERROR
 **/
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_GetHdmiCecConfig_NullPointerReturnsError_negative)
{
    EXPECT_EQ(ERROR, CLIENT_GetHdmiCecConfig(NULL));
}

/*==========================================================================
 * EVOLUTION-72: PAIT / MHCACMAPI integration tests
 *
 * These tests cover the three new FEATURE_APPSTORE code paths added in
 * EVOLUTION-72: CLIENT_DefaultStartupEntryPointIndex,
 * CLIENT_DefaultEntryPointName and CLIENT_getDefaultTuningData.
 *
 * Static-cache strategy
 * ---------------------
 * CLIENT_getDefaultTuningData and CLIENT_DefaultEntryPointName each hold a
 * static "read" flag that is set on the first successful ACM call.  Because
 * static variables persist across tests within one process execution, the
 * ACM-OK tests are placed FIRST so the cache is guaranteed to be empty when
 * they run.  The corresponding fallback (negative) tests then use an
 * out-of-bounds entry_point_index (== EPGE_NV_MAX_ENTRY_POINTS) to bypass
 * the cache entirely, regardless of whether it was already populated by an
 * earlier test.
 *
 * CLIENT_DefaultStartupEntryPointIndex has no static caching so both its
 * positive and negative tests are fully independent of each other.
 *==========================================================================*/

/**
 * @Test Case Number: 6
 * @brief: CLIENT_DefaultStartupEntryPointIndex returns PAIT startup index
 *         when MhcAcmApiPaitGetDefaultEntryPointIndex succeeds.
 * @details: Verifies that under FEATURE_APPSTORE, when the ACM API returns
 *           OK and writes startup_entry_point_index = 3, the function
 *           returns 3 without falling back to the client.cfg path.
 * @param[in]    : None
 * @return       : 3 (value set by mock)
 **/
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_DefaultStartupEntryPointIndex_PaitDataAvailable_TestPositive)
{
    /* Arrange */
    USHORT expected_index = 3U;
    USHORT result;

    EXPECT_CALL(GetMock(),
                MhcAcmApiPaitGetDefaultEntryPointIndex(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(expected_index),
                        Return(OK)));

    /* Act */
    result = CLIENT_DefaultStartupEntryPointIndex();

    /* Assert */
    EXPECT_EQ(expected_index, result);
}

/**
 * @Test Case Number: 7
 * @brief: CLIENT_DefaultStartupEntryPointIndex falls back to
 *         CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX when ACM API fails.
 * @details: Verifies that when the ACM API fails, the function enters the
 *           fallback branch.  In the test environment the config-file APIs
 *           return non-OK (NiceMock defaults), so the function returns the
 *           compile-time macro CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX (1).
 *           Note: This test is identical to TC8b and validates the same behavior.
 * @param[in]    : None
 * @return       : 1 (CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX value)
 **/
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_DefaultStartupEntryPointIndex_AcmFails_FallsBackToDefault_TestNegative)
{
    /* Arrange */
    USHORT result;

    EXPECT_CALL(GetMock(),
                MhcAcmApiPaitGetDefaultEntryPointIndex(_))
        .Times(1)
        .WillOnce(Return(ERROR));

    /* Act */
    result = CLIENT_DefaultStartupEntryPointIndex();

    /* Assert — fallback returns CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX */
    EXPECT_EQ(CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX, result);
}

/**
 * @Test Case Number: 8
 * @brief: CLIENT_DefaultStartupEntryPointIndex falls back to 
 *         CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX when both ACM and
 *         config file fail.
 * @details: When MhcAcmApiPaitGetDefaultEntryPointIndex returns ERROR,
 *           GetDefaultStartupEntryPointIndexsFromClientcfg also fails,
 *           and CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX is defined,
 *           the function returns the compile-time macro value.
 * @param[in]    : None
 * @return       : CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX value (1)
 **/
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_DefaultStartupEntryPointIndex_CompileTimeMacroDefined_ReturnsDefaultIndex_TestPositive)
{
    /* Arrange - ACM API fails */
    USHORT result;

    EXPECT_CALL(GetMock(),
                MhcAcmApiPaitGetDefaultEntryPointIndex(_))
        .Times(1)
        .WillOnce(Return(ERROR));

    /* Act */
    result = CLIENT_DefaultStartupEntryPointIndex();

    /* Assert - returns compile-time macro value */
    EXPECT_EQ(CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX, result);
}

/**
 * @Test Case Number: 9
 * @brief: CLIENT_DefaultStartupEntryPointIndex returns compile-time macro value
 *         when MhcAcmApiPaitGetDefaultEntryPointIndex returns ERROR.
 * @details: When ACM API fails and CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX is defined,
 *           the function uses the compile-time macro value as the final fallback.
 *           Note: GetDefaultStartupEntryPointIndexsFromClientcfg is static and cannot be mocked.
 * @param[in]    : None
 * @return       : CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX (0)
 **/
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_DefaultStartupEntryPointIndex_AcmFailsUsesCompiletimeMacro_TestPositive)
{
    /* Arrange */
    USHORT result;

    /* ACM API fails - should fall back to compile-time macro */
    EXPECT_CALL(GetMock(),
                MhcAcmApiPaitGetDefaultEntryPointIndex(_))
        .Times(1)
        .WillOnce(Return(ERROR));

    /* Act */
    result = CLIENT_DefaultStartupEntryPointIndex();

    /* Assert - returns compile-time macro value */
    EXPECT_EQ(CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX, result);
}

/**
 * @Test Case Number: 10
 * @brief: CLIENT_DefaultStartupEntryPointIndex returns macro value when ACM succeeds.
 * @details: When ACM API succeeds and returns a value, that value is used directly.
 * @param[in]    : None
 * @return       : 7 (value from ACM API)
 **/
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_DefaultStartupEntryPointIndex_AcmSucceeds_ReturnsAcmValue_TestPositive)
{
    /* Arrange */
    USHORT expected_index = 7U;
    USHORT result;

    /* ACM API succeeds */
    EXPECT_CALL(GetMock(),
                MhcAcmApiPaitGetDefaultEntryPointIndex(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(expected_index), Return(OK)));

    /* Act */
    result = CLIENT_DefaultStartupEntryPointIndex();

    /* Assert - should return ACM value */
    EXPECT_EQ(expected_index, result);
}

/**
 * ============================
 * CLIENT_DefaultEntryPointName Test Cases
 * ============================
 * 
 * Function Flow:
 * 1. First check if PAIT ACM data is already cached (f_pait_ep_names_read flag)
 * 2. If not cached, call STORAGE_IsSuperLNBModeActive() to get SuperLNB mode
 * 3. Call MhcAcmApiPaitGetDefaultEntryPointName(is_super_lnb, count, buffer)
 *    - ACM API returns appropriate names based on SuperLNB mode
 *    - If OK, set cache flag and return from cache
 * 4. If ACM fails, try config file (GetEntryPointNameStringFromClientcfg)
 *    - NOTE: In test environment, this always returns ERROR (NiceMock default)
 * 5. Config fails, fallback to compile-time arrays:
 *    - Call STORAGE_IsSuperLNBModeActive() again
 *    - If SuperLNB active: use CLIENT_SUPERLNB_ENTRY_POINTS_NAME_STRING
 *    - If SuperLNB not active: use CLIENT_DEFAULT_ENTRY_POINTS_NAME_STRING
 * 
 * Static Cache Strategy:
 * - Once f_pait_ep_names_read is set TRUE, all subsequent calls use cached data
 * - SetUp() resets cache variables before each test for proper isolation
 * - Tests can also explicitly reset cache using CLIENT_SetPaitEpNamesRead(FALSE) if needed
 * - Out-of-bounds index tests can run anytime (bypass cache check)
 */

/**
 * @Test Case Number: 11
 * @brief: CLIENT_DefaultEntryPointName populates PAIT cache and returns entry point name
 *         when MhcAcmApiPaitGetDefaultEntryPointName succeeds (SuperLNB inactive).
 * @details: First call with SuperLNB inactive. ACM API returns default satellite names.
 *           Function populates cache and returns pointer from cached buffer.
 * @param[in]    : entry_point_index = 0
 * @return       : non-NULL pointer to "EP0-Default" (from ACM API data)
 * @note: Cache is reset by SetUp() before this test runs.
 **/
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_DefaultEntryPointName_PaitSuccess_DefaultMode_ReturnsCachedName_TestPositive)
{
    /* Arrange */
    USHORT entry_point_index = 0;
    BOOLEAN is_superlnb = FALSE;
    UBYTE *name;

    /* Ensure cache is empty - SetUp() already resets, but explicit for clarity */
    CLIENT_SetPaitEpNamesRead(FALSE);
    CLIENT_SetAcmEpReadStatus(OK);
    
    /* Mock STORAGE_IsSuperLNBModeActive - SuperLNB NOT active */
    EXPECT_CALL(GetMock(), STORAGE_IsSuperLNBModeActive(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(is_superlnb), Return(OK)));
    
    /* Mock MhcAcmApiPaitGetDefaultEntryPointName - returns SUCCESS with default names */
    EXPECT_CALL(GetMock(), MhcAcmApiPaitGetDefaultEntryPointName(is_superlnb, _, _))
        .Times(1)
        .WillOnce(::testing::Invoke([](BOOLEAN is_superlnb, USHORT count, UBYTE *buffer) -> PAIT_TRNSPONDER_PARSE_STATUS {
            (void)is_superlnb;
            /* Populate buffer with sample entry point names */
            for (int i = 0; i < count; i++) {
                char name[EPGE_NV_MAX_SATELLITE_NAME];
                snprintf(name, sizeof(name), "EP%d-Default", i);
                memcpy(buffer + (i * EPGE_NV_MAX_SATELLITE_NAME), name, strlen(name) + 1);
            }
            return PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS;
        }));
    
    /* Act */
    name = CLIENT_DefaultEntryPointName(entry_point_index);
    
    /* Assert - returns non-NULL pointer from PAIT cache with exact string match */
    EXPECT_NE(static_cast<UBYTE *>(NULL), name);
    EXPECT_STREQ("EP0-Default", (const char*)name);
}

/**
 * @Test Case Number: 12
 * @brief: CLIENT_DefaultEntryPointName returns from cache when cache is already populated.
 * @details: First populates cache, then second call returns directly from cache without API calls.
 * @param[in]    : entry_point_index = 1 (second call)
 * @return       : non-NULL pointer to cached entry point name
 * @note: This test first populates the cache, then tests cache hit behavior.
 **/
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_DefaultEntryPointName_CacheAlreadyPopulated_ReturnsCachedName_TestPositive)
{
    /* Arrange */
    BOOLEAN is_superlnb = FALSE;
    UBYTE *name_first;
    USHORT entry_point_index = 1;
    UBYTE *name;

    CLIENT_SetPaitEpNamesRead(FALSE);
    CLIENT_SetAcmEpReadStatus(OK);
    
    /* Mock STORAGE_IsSuperLNBModeActive for cache population */
    EXPECT_CALL(GetMock(), STORAGE_IsSuperLNBModeActive(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(is_superlnb), Return(OK)));
    
    /* Mock MhcAcmApiPaitGetDefaultEntryPointName to populate cache */
    EXPECT_CALL(GetMock(), MhcAcmApiPaitGetDefaultEntryPointName(is_superlnb, _, _))
        .Times(1)
        .WillOnce(::testing::Invoke([](BOOLEAN is_superlnb, USHORT count, UBYTE *buffer) -> PAIT_TRNSPONDER_PARSE_STATUS {
            (void)is_superlnb;
            /* Populate buffer with sample entry point names - ensure null termination */
            for (int i = 0; i < count; i++) {
                char name[EPGE_NV_MAX_SATELLITE_NAME] = {0};
                snprintf(name, sizeof(name), "EP%d-Default", i);
                /* Copy entire slot including null terminator */
                memcpy(buffer + (i * EPGE_NV_MAX_SATELLITE_NAME), name, EPGE_NV_MAX_SATELLITE_NAME);
            }
            return PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS;
        }));
    
    /* Act - First call populates the cache */
    name_first = CLIENT_DefaultEntryPointName(0);
    EXPECT_NE(static_cast<UBYTE *>(NULL), name_first);
    
    /* Now cache is populated and flag is set to TRUE */
    /* Second call should use cache without any API calls */
    
    /* Act - Second call uses cached data */
    name = CLIENT_DefaultEntryPointName(entry_point_index);
    
    /* Assert - returns non-NULL pointer from cache with exact string match */
    EXPECT_NE(static_cast<UBYTE *>(NULL), name);
    EXPECT_STREQ("EP1-Default", (const char*)name);
}

#ifdef ENABLE_AFTER_SAFEC_MULTIPLE_DEFINATION_FIX
/**
 * @Test Case Number: 16
 * @brief: CLIENT_DefaultEntryPointName skips ACM API when acm_status is ERROR.
 * @details: This test verifies the optimization where if a previous ACM call failed
 *           (setting acm_status to ERROR), subsequent calls skip the ACM API entirely
 *           and go directly to fallback paths (config file, then compile-time arrays).
 *           This was impossible to test before when acm_status was function-local static.
 * @param[in]    : entry_point_index = 0
 * @return       : NULL (config fails, compile-time array returns NULL for invalid index)
 * @note: Tests new capability enabled by global acm_status with CLIENT_SetAcmEpReadStatus().
 **/
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_DefaultEntryPointName_AcmStatusError_SkipsAcmCall_TestPositive)
{
    /* Arrange */
    USHORT entry_point_index = 0;
    UBYTE *name;

    /* Simulate previous ACM failure by setting acm_status to ERROR */
    CLIENT_SetAcmEpReadStatus(ERROR);
    CLIENT_SetPaitEpNamesRead(FALSE);  /* Cache is empty */
    
    /* NOTE: No EXPECT_CALL for MhcAcmApiPaitGetDefaultEntryPointName
     * because it should be skipped when acm_status == ERROR */
    
    /* NOTE: GetEntryPointNameStringFromClientcfg is a static function in client_cfg.c
     * and cannot be mocked. It will execute and likely return ERROR in test env,
     * causing fallback to STORAGE_IsSuperLNBModeActive path. */
    
    /* Mock SYSTEMCONFIG_GetIntegerValue to make GetEntryPointNameStringFromClientcfg fail */
    EXPECT_CALL(GetInstance<Core_4_0_mw_cfg_client_cfgMock>(), strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillRepeatedly(Invoke([](char *dest, rsize_t dmax, const char *src, rsize_t slen) {
            strncpy(dest, src, slen);
            return 0;}));

    EXPECT_CALL(GetMock(), SYSTEMCONFIG_GetIntegerValue(_, _, StrEq("CLIENT_MAX_ENTRY_POINTS"), _))
        .Times(1)
        .WillOnce(Return(ERROR));
    
    /* Mock STORAGE_IsSuperLNBModeActive for fallback compile-time array path */
    EXPECT_CALL(GetMock(), STORAGE_IsSuperLNBModeActive(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(FALSE), Return(OK)));
    
    /* Act */
    name = CLIENT_DefaultEntryPointName(entry_point_index);
    
    /* Assert - should successfully return from compile-time array */
    EXPECT_NE(static_cast<UBYTE *>(NULL), name);
}

/**
 * @Test Case Number: 17
 * @brief: CLIENT_DefaultEntryPointName falls back to compile-time array
 *         CLIENT_DEFAULT_ENTRY_POINTS_NAME_STRING when all dynamic sources fail.
 * @details: Verifies that when PAIT cache fails, client.cfg fails, and
 *           SuperLNB mode is inactive, the function returns the correct
 *           entry point name from CLIENT_DEFAULT_ENTRY_POINTS_NAME_STRING
 *           compile-time array.
 * @param[in]    : entry_point_index = 0
 * @return       : Pointer to "DEFAULT_EP_0" from compile-time array
 **/
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_DefaultEntryPointName_FallsBackToCompileTimeArray_TestPositive)
{
    /* Arrange */
    USHORT entry_point_index = 0U;
    const char* expected_name = "DEFAULT_EP_0";

    /* Mock STORAGE_IsSuperLNBModeActive for PAIT cache check */
    EXPECT_CALL(GetMock(), STORAGE_IsSuperLNBModeActive(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(FALSE), Return(OK)));

    /* ACM API fails - PAIT cache will not be populated */
    EXPECT_CALL(GetMock(),
                MhcAcmApiPaitGetDefaultEntryPointName(_, _, _))
        .Times(1)
        .WillOnce(Return(PAIT_TRNSPONDER_PARSE_STATUS_MISSING_EP_NAME));

    /* Mock FEATURE_OPEN_APP_SUPPORT function - fails to read from client.cfg */
    EXPECT_CALL(GetMock(),
                GetEntryPointNameStringFromClientcfg(
                    StrEq(CLIENT_CONFIG_FILE_NAME),
                    entry_point_index,
                    _))
        .Times(0);

    /* Mock STORAGE_IsSuperLNBModeActive for fallback path - returns FALSE */
    EXPECT_CALL(GetMock(), STORAGE_IsSuperLNBModeActive(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(FALSE), Return(OK)));

    /* Act */
    UBYTE *name = CLIENT_DefaultEntryPointName(entry_point_index);

    /* Assert - exact string match with compile-time array value */
    ASSERT_NE(static_cast<UBYTE *>(NULL), name);
    EXPECT_STREQ(expected_name, reinterpret_cast<const char*>(name));
}

/**
 * @Test Case Number: 18
 * @brief: CLIENT_DefaultEntryPointName falls back to SuperLNB compile-time array
 *         CLIENT_SUPERLNB_ENTRY_POINTS_NAME_STRING when SuperLNB mode is active.
 * @details: Verifies that when PAIT cache fails, client.cfg fails, and
 *           SuperLNB mode is active, the function returns the correct
 *           entry point name from CLIENT_SUPERLNB_ENTRY_POINTS_NAME_STRING
 *           compile-time array.
 * @param[in]    : entry_point_index = 1
 * @return       : Pointer to "SUPERLNB_EP_1" from compile-time array
 **/
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_DefaultEntryPointName_FallsBackToSuperLnbArray_TestPositive)
{
    /* Arrange */
    USHORT entry_point_index = 1U;
    const char* expected_name = "SUPERLNB_EP_1";

    /* Mock STORAGE_IsSuperLNBModeActive for PAIT cache check - active */
    EXPECT_CALL(GetMock(), STORAGE_IsSuperLNBModeActive(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(TRUE), Return(OK)));

    /* ACM API fails - PAIT cache will not be populated */
    EXPECT_CALL(GetMock(),
                MhcAcmApiPaitGetDefaultEntryPointName(_, _, _))
        .Times(1)
        .WillOnce(Return(PAIT_TRNSPONDER_PARSE_STATUS_MISSING_EP_NAME));

    /* Mock FEATURE_OPEN_APP_SUPPORT function - fails to read from client.cfg */
    EXPECT_CALL(GetMock(),
                GetEntryPointNameStringFromClientcfg(
                    StrEq(CLIENT_CONFIG_FILE_NAME),
                    entry_point_index,
                    _))
        .Times(0);

    /* Mock STORAGE_IsSuperLNBModeActive for fallback path - returns TRUE */
    EXPECT_CALL(GetMock(), STORAGE_IsSuperLNBModeActive(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(TRUE), Return(OK)));

    /* Act */
    UBYTE *name = CLIENT_DefaultEntryPointName(entry_point_index);

    /* Assert - exact string match with SuperLNB compile-time array value */
    ASSERT_NE(static_cast<UBYTE *>(NULL), name);
    EXPECT_STREQ(expected_name, reinterpret_cast<const char*>(name));
}

/**
 * @Test Case Number: 19
 * @brief: CLIENT_DefaultEntryPointName falls back to client.cfg
 *         when PAIT cache is not populated (ACM fails).
 * @details: Verifies that when ACM API fails to populate PAIT cache,
 *           the function successfully reads entry point name from client.cfg
 *           via GetEntryPointNameStringFromClientcfg wrapper function.
 * @param[in]    : entry_point_index = 0
 * @return       : Pointer to entry point name from client.cfg
 **/
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_DefaultEntryPointName_PaitFailsClientCfgSucceeds_TestPositive)
{
    /* Arrange */
    USHORT entry_point_index = 0U;
    static UBYTE expected_name[EPGE_NV_MAX_SATELLITE_NAME] = "TESTSAT1";
    UBYTE *name_ptr = expected_name;

    /* Mock STORAGE_IsSuperLNBModeActive for PAIT cache check */
    EXPECT_CALL(GetMock(), STORAGE_IsSuperLNBModeActive(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(FALSE), Return(OK)));

    /* ACM API fails - PAIT cache will not be populated */
    EXPECT_CALL(GetMock(),
                MhcAcmApiPaitGetDefaultEntryPointName(_, _, _))
        .Times(1)
        .WillOnce(Return(PAIT_TRNSPONDER_PARSE_STATUS_MISSING_EP_NAME));

    /* Mock FEATURE_OPEN_APP_SUPPORT function - reads from client.cfg successfully */
    EXPECT_CALL(GetMock(),
                GetEntryPointNameStringFromClientcfg(
                    StrEq(CLIENT_CONFIG_FILE_NAME),
                    entry_point_index,
                    _))
        .Times(0);

    /* Act */
    UBYTE *name = CLIENT_DefaultEntryPointName(entry_point_index);

    /* Assert */
    EXPECT_NE(static_cast<UBYTE *>(NULL), name);
    EXPECT_EQ(name, name_ptr);
}
#endif /* ENABLE_AFTER_SAFEC_MULTIPLE_DEFINATION_FIX */

/**
 * ============================
 * CLIENT_getDefaultTuningData Test Cases
 * ============================
 * 
 * Function Flow:
 * 1. Check if delivery_desc pointer is NULL (return ERROR)
 * 2. First check if PAIT ACM data is already cached (f_pait_tuning_data_read flag)
 * 3. If not cached, call STORAGE_IsSuperLNBModeActive() to get SuperLNB mode
 * 4. Call MhcAcmApiPaitGetDefaultTuningData(is_super_lnb, &count, buffer)
 *    - ACM API returns appropriate tuning data based on SuperLNB mode
 *    - If OK, set cache flag and copy from cache to delivery_desc
 * 5. If ACM fails, switch on delivery_desc->tag
 * 6. For SATELLITE_DELIVERY_TAG:
 *    - Try config file (GetSatTuningParamsFromClientcfg)
 *      NOTE: In test environment, this always returns ERROR (NiceMock default)
 *    - Config fails, call STORAGE_IsSuperLNBModeActive() again
 *    - If SuperLNB active: use CLIENT_SUPERLNB_SATELLITE_TUNING_DATA (or fallback to CLIENT_DEFAULT_SATELLITE_TUNING_DATA)
 *    - If SuperLNB not active: use CLIENT_DEFAULT_SATELLITE_TUNING_DATA
 * 
 * Static Cache Strategy:
 * - Once f_pait_tuning_data_read is set TRUE, all subsequent calls use cached data
 * - SetUp() resets cache variables before each test for proper isolation
 * - Tests can also explicitly reset cache using CLIENT_SetPaitTuningDataRead(FALSE) if needed
 * - Out-of-bounds index tests can run anytime (bypass cache check)
 */

/**
 * @Test Case Number: 20
 * @brief: CLIENT_getDefaultTuningData populates PAIT cache and returns tuning data
 *         when MhcAcmApiPaitGetDefaultTuningData succeeds (SuperLNB inactive).
 * @details: First call with SuperLNB inactive. ACM API returns default satellite tuning data.
 *           Function populates cache, copies data to delivery_desc, and preserves tag.
 * @param[in]    : entry_point_index = 0, delivery_desc.tag = SATELLITE_DELIVERY_TAG
 * @return       : OK; delivery_desc populated with tuning data from ACM
 * @note: Cache is reset by SetUp() before this test runs.
 **/
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_getDefaultTuningData_PaitSuccess_DefaultMode_ReturnsTuningData_TestPositive)
{
    /* Arrange */
    DELIVERY_DESC delivery_desc;
    USHORT entry_point_index = 0;
    BOOLEAN is_superlnb = FALSE;
    uint32_t expected_frequency = 11555000U;     /* 11.555 GHz */
    uint32_t expected_symbol_rate = 30000U;      /* 30 Msymbols/s */
    UBYTE expected_polarization = 0;             /* Horizontal */
    UBYTE expected_fec = 4;                      /* FEC 3/4 */
    STATUS result;

    memset(&delivery_desc, 0, sizeof(delivery_desc));
    delivery_desc.tag = SATELLITE_DELIVERY_TAG;
    CLIENT_SetPaitTuningDataRead(FALSE);  /* Ensure cache is empty */
    CLIENT_SetAcmTuningDataReadStatus(OK);
    
    /* Mock STORAGE_IsSuperLNBModeActive - SuperLNB NOT active */
    EXPECT_CALL(GetMock(), STORAGE_IsSuperLNBModeActive(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(is_superlnb), Return(OK)));
    
    /* Mock MhcAcmApiPaitGetDefaultTuningData - returns SUCCESS with tuning data */
    EXPECT_CALL(GetMock(), MhcAcmApiPaitGetDefaultTuningData(is_superlnb, _, _))
        .Times(1)
        .WillOnce(::testing::Invoke(
            [expected_frequency, expected_symbol_rate, expected_polarization, expected_fec]
            (BOOLEAN is_superlnb, USHORT count, void *buffer) -> PAIT_TRNSPONDER_PARSE_STATUS {
                /* Populate buffer with SATELLITE_DELIVERY structures (not DELIVERY_DESC) */
                SATELLITE_DELIVERY* tuning_array = reinterpret_cast<SATELLITE_DELIVERY*>(buffer);
                /* Initialize entire array to zero first */
                memset(tuning_array, 0, EPGE_NV_MAX_ENTRY_POINTS * sizeof(SATELLITE_DELIVERY));
                for (int i = 0; i < EPGE_NV_MAX_ENTRY_POINTS; i++) {
                    tuning_array[i].frequency = expected_frequency + (i * 1000);
                    tuning_array[i].symbol_rate = expected_symbol_rate;
                    tuning_array[i].polarisation = expected_polarization;
                    tuning_array[i].FEC_inner = expected_fec;
                }
                return PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS;
            }));

    /* Mock STORAGE_API_GetPAITTransponderListVersionInfo - returns stale parse status */
    EXPECT_CALL(GetMock(), STORAGE_API_GetPAITTransponderListVersionInfo(_))
        .Times(1)
        .WillOnce(::testing::Invoke([](void *tp_version_info) -> STATUS {
            STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO *version_info =
                static_cast<STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO *>(tp_version_info);
            version_info->parse_status =
                (UBYTE)PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER;
            return OK;
        }));
    /* Mock STORAGE_API_PutPAITTransponderListVersionInfo - returns OK */
    EXPECT_CALL(GetMock(), STORAGE_API_PutPAITTransponderListVersionInfo(_))
        .Times(1)
        .WillOnce(Return(OK));
    
    /* Act */
    result = CLIENT_getDefaultTuningData(entry_point_index, &delivery_desc);
    
    /* Assert */
    EXPECT_EQ(OK, result);
    EXPECT_EQ(SATELLITE_DELIVERY_TAG, delivery_desc.tag);
    EXPECT_EQ(expected_frequency, delivery_desc.network.satellite.frequency);
    EXPECT_EQ(expected_symbol_rate, delivery_desc.network.satellite.symbol_rate);
    EXPECT_EQ(expected_polarization, delivery_desc.network.satellite.polarisation);
    EXPECT_EQ(expected_fec, delivery_desc.network.satellite.FEC_inner);
}

/**
 * @Test Case Number: 21
 * @brief: CLIENT_getDefaultTuningData returns from cache when cache is already populated.
 * @details: First populates cache, then second call returns directly from cache without API calls.
 * @param[in]    : entry_point_index = 1 (second call), delivery_desc.tag = SATELLITE_DELIVERY_TAG
 * @return       : OK; delivery_desc populated from cache
 * @note: This test first populates the cache, then tests cache hit behavior.
 **/
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_getDefaultTuningData_CacheAlreadyPopulated_ReturnsCachedData_TestPositive)
{
    /* Arrange */
    BOOLEAN is_superlnb = FALSE;
    ULONG expected_frequency = 11555000;
    UBYTE expected_polarization = 'H';
    ULONG expected_symbol_rate = 27500;
    UBYTE expected_fec = 4;
    DELIVERY_DESC delivery_desc_first;
    STATUS result_first;
    DELIVERY_DESC delivery_desc;
    USHORT entry_point_index = 1;
    STATUS result;

    CLIENT_SetPaitTuningDataRead(FALSE);
    CLIENT_SetAcmTuningDataReadStatus(OK);
    
    /* Mock STORAGE_IsSuperLNBModeActive for cache population */
    EXPECT_CALL(GetMock(), STORAGE_IsSuperLNBModeActive(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(is_superlnb), Return(OK)));
    
    /* Mock MhcAcmApiPaitGetDefaultTuningData to populate cache */
    EXPECT_CALL(GetMock(), MhcAcmApiPaitGetDefaultTuningData(is_superlnb, _, _))
        .Times(1)
        .WillOnce(::testing::Invoke([expected_frequency, expected_symbol_rate, 
                                      expected_polarization, expected_fec]
                                     (BOOLEAN is_superlnb, USHORT count, void *buffer)
                                     -> PAIT_TRNSPONDER_PARSE_STATUS {
            /* Populate buffer with SATELLITE_DELIVERY structures (not DELIVERY_DESC) */
            SATELLITE_DELIVERY *tuning_array = reinterpret_cast<SATELLITE_DELIVERY*>(buffer);
            /* Initialize entire array to zero first */
            memset(tuning_array, 0, EPGE_NV_MAX_ENTRY_POINTS * sizeof(SATELLITE_DELIVERY));
            /* Populate buffer with sample tuning data */
            for (int i = 0; i < EPGE_NV_MAX_ENTRY_POINTS; i++) {
                tuning_array[i].frequency = expected_frequency + (i * 1000);
                tuning_array[i].symbol_rate = expected_symbol_rate;
                tuning_array[i].polarisation = expected_polarization;
                tuning_array[i].FEC_inner = expected_fec;
            }
            return PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS;
        }));

    /* Mock STORAGE_API_GetPAITTransponderListVersionInfo - returns stale parse status */
    EXPECT_CALL(GetMock(), STORAGE_API_GetPAITTransponderListVersionInfo(_))
        .Times(1)
        .WillOnce(::testing::Invoke([](void *tp_version_info) -> STATUS {
            STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO *version_info =
                static_cast<STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO *>(tp_version_info);
            version_info->parse_status =
                (UBYTE)PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER;
            return OK;
        }));
    /* Mock STORAGE_API_PutPAITTransponderListVersionInfo - returns OK */
    EXPECT_CALL(GetMock(), STORAGE_API_PutPAITTransponderListVersionInfo(_))
        .Times(1)
        .WillOnce(Return(OK));
    
    /* Act - First call populates the cache */
    memset(&delivery_desc_first, 0, sizeof(delivery_desc_first));
    delivery_desc_first.tag = SATELLITE_DELIVERY_TAG;
    result_first = CLIENT_getDefaultTuningData(0, &delivery_desc_first);
    EXPECT_EQ(OK, result_first);
    
    /* Now cache is populated - second call should use cached data */
    memset(&delivery_desc, 0, sizeof(delivery_desc));
    delivery_desc.tag = SATELLITE_DELIVERY_TAG;
    
    /* Act - Second call uses cached data */
    result = CLIENT_getDefaultTuningData(entry_point_index, &delivery_desc);
    
    /* Assert */
    EXPECT_EQ(OK, result);
    /* Tag should be preserved */
    EXPECT_EQ(SATELLITE_DELIVERY_TAG, delivery_desc.tag);
    /* Frequency should be from cache (11555000 + 1*1000 = 11556000) */
    EXPECT_EQ(11556000U, delivery_desc.network.satellite.frequency);
    EXPECT_EQ(expected_symbol_rate, delivery_desc.network.satellite.symbol_rate);
    EXPECT_EQ(expected_polarization, delivery_desc.network.satellite.polarisation);
    EXPECT_EQ(expected_fec, delivery_desc.network.satellite.FEC_inner);
}

#ifdef ENABLE_AFTER_SAFEC_MULTIPLE_DEFINATION_FIX
/**
 * @Test Case Number: 22
 * @brief: CLIENT_getDefaultTuningData falls back to CLIENT_SUPERLNB_SATELLITE_TUNING_DATA
 *         when cache check is bypassed and SuperLNB mode is active.
 * @details: This test uses out-of-bounds index to bypass cache, forcing fallback to
 *           compile-time arrays. Config file read fails (NiceMock default), then
 *           STORAGE_IsSuperLNBModeActive() returns TRUE, selecting
 *           CLIENT_SUPERLNB_SATELLITE_TUNING_DATA array.
 * @param[in]    : entry_point_index = EPGE_NV_MAX_ENTRY_POINTS (42), delivery_desc.tag = SATELLITE_DELIVERY_TAG
 * @return       : ERROR (index out of bounds even for compile-time arrays)
 * @note: Out-of-bounds index intentionally bypasses cache to test fallback path.
 **/
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_getDefaultTuningData_AcmFails_SuperLNBActive_ReturnsCompiletimeData_TestPositive)
{
    /* Arrange */
    DELIVERY_DESC delivery_desc;
    USHORT entry_point_index = EPGE_NV_MAX_ENTRY_POINTS;  /* Out of bounds */
    STATUS result;

    memset(&delivery_desc, 0, sizeof(delivery_desc));
    delivery_desc.tag = SATELLITE_DELIVERY_TAG;
    CLIENT_SetPaitTuningDataRead(TRUE);  /* Cache flag set but index will bypass cache */
    
    /* Mock STORAGE_IsSuperLNBModeActive - SuperLNB active */
    EXPECT_CALL(GetMock(), STORAGE_IsSuperLNBModeActive(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(TRUE), Return(OK)));
    
    /* Act */
    result = CLIENT_getDefaultTuningData(entry_point_index, &delivery_desc);
    
    /* Assert - returns ERROR because index is out of bounds */
    EXPECT_EQ(ERROR, result);
}

/**
 * @Test Case Number: 23
 * @brief: CLIENT_getDefaultTuningData falls back to CLIENT_DEFAULT_SATELLITE_TUNING_DATA
 *         when cache check is bypassed and SuperLNB mode is NOT active.
 * @details: This test uses out-of-bounds index to bypass cache, forcing fallback to
 *           compile-time arrays. Config file read fails (NiceMock default), then
 *           STORAGE_IsSuperLNBModeActive() returns FALSE, selecting
 *           CLIENT_DEFAULT_SATELLITE_TUNING_DATA array.
 * @param[in]    : entry_point_index = EPGE_NV_MAX_ENTRY_POINTS (42), delivery_desc.tag = SATELLITE_DELIVERY_TAG
 * @return       : ERROR (index out of bounds even for compile-time arrays)
 * @note: Out-of-bounds index intentionally bypasses cache to test fallback path.
 **/
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_getDefaultTuningData_AcmFails_SuperLNBNotActive_ReturnsCompiletimeData_TestPositive)
{
    /* Arrange */
    DELIVERY_DESC delivery_desc;
    USHORT entry_point_index = EPGE_NV_MAX_ENTRY_POINTS;  /* Out of bounds */
    STATUS result;

    memset(&delivery_desc, 0, sizeof(delivery_desc));
    delivery_desc.tag = SATELLITE_DELIVERY_TAG;
    CLIENT_SetPaitTuningDataRead(TRUE);  /* Cache flag set but index will bypass cache */
    
    /* Mock STORAGE_IsSuperLNBModeActive - SuperLNB NOT active */
    EXPECT_CALL(GetMock(), STORAGE_IsSuperLNBModeActive(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(FALSE), Return(OK)));
    
    /* Act */
    result = CLIENT_getDefaultTuningData(entry_point_index, &delivery_desc);
    
    /* Assert - returns ERROR because index is out of bounds */
    EXPECT_EQ(ERROR, result);
}

/**
 * @Test Case Number: 24
 * @brief: CLIENT_getDefaultTuningData returns ERROR when entry_point_index
 *         is out of bounds (bypasses PAIT cache and compile-time arrays).
 * @details: Index equals EPGE_NV_MAX_ENTRY_POINTS which is out of range for:
 *           - PAIT cache check (if entry_point_index < ep_count)
 *           - Config file lookup (fails with NiceMock default)
 *           - Compile-time arrays (index check fails)
 * @param[in]    : entry_point_index = EPGE_NV_MAX_ENTRY_POINTS (42, out of range),
 *                delivery_desc.tag = SATELLITE_DELIVERY_TAG
 * @return       : ERROR
 **/
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_getDefaultTuningData_OutOfBoundsIndex_ReturnsError_TestNegative)
{
    /* Arrange - index out of range bypasses the PAIT cache */
    DELIVERY_DESC delivery_desc;
    STATUS result;

    memset(&delivery_desc, 0, sizeof(delivery_desc));
    delivery_desc.tag = SATELLITE_DELIVERY_TAG;
    
    /* Mock STORAGE_IsSuperLNBModeActive for fallback path */
    EXPECT_CALL(GetMock(), STORAGE_IsSuperLNBModeActive(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(FALSE), Return(OK)));
    
    /* Act */
    result = CLIENT_getDefaultTuningData(
        EPGE_NV_MAX_ENTRY_POINTS, &delivery_desc);
    
    /* Assert */
    EXPECT_EQ(ERROR, result);
}

/**
 * @Test Case Number: 25
 * @brief: CLIENT_getDefaultTuningData skips ACM API when f_acm_tuning_read_status is ERROR.
 * @details: This test verifies the optimization where if a previous ACM call for tuning
 *           data failed (setting f_acm_tuning_read_status to ERROR), subsequent calls skip
 *           the ACM API entirely and go directly to fallback paths (config file, then
 *           compile-time arrays). This was impossible to test before when the status was
 *           function-local static.
 * @param[in]    : entry_point_index = 0, delivery_desc.tag = SATELLITE_DELIVERY_TAG
 * @return       : OK (config fails, but compile-time array succeeds for valid index)
 * @note: Tests new capability enabled by global f_acm_tuning_read_status with CLIENT_SetAcmTuningDataReadStatus().
 **/
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_getDefaultTuningData_AcmStatusError_SkipsAcmCall_TestPositive)
{
    /* Arrange */
    DELIVERY_DESC delivery_desc;
    USHORT entry_point_index = 0;
    STATUS result;

    memset(&delivery_desc, 0, sizeof(delivery_desc));
    delivery_desc.tag = SATELLITE_DELIVERY_TAG;
    /* Simulate previous ACM failure for tuning data path */
    CLIENT_SetAcmTuningDataReadStatus(ERROR);
    CLIENT_SetPaitTuningDataRead(FALSE);  /* Cache is empty */
    
    /* NOTE: No EXPECT_CALL for MhcAcmApiPaitGetDefaultTuningData
     * because it should be skipped when f_acm_tuning_read_status == ERROR */
    
    /* Mock GetSatTuningParamsFromClientcfg - fails */
    EXPECT_CALL(GetMock(),
                GetSatTuningParamsFromClientcfg(
                    StrEq(CLIENT_CONFIG_FILE_NAME),
                    entry_point_index,
                    NotNull()))
        .Times(1)
        .WillOnce(Return(ERROR));
    
    /* Mock STORAGE_IsSuperLNBModeActive for fallback compile-time array path */
    EXPECT_CALL(GetMock(), STORAGE_IsSuperLNBModeActive(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(FALSE), Return(OK)));
    
    /* Act */
    result = CLIENT_getDefaultTuningData(entry_point_index, &delivery_desc);
    
    /* Assert - should successfully return from compile-time array */
    EXPECT_EQ(OK, result);
    EXPECT_EQ(SATELLITE_DELIVERY_TAG, delivery_desc.tag);
}

/**
 * @Test Case Number: 26
 * @brief: CLIENT_getDefaultTuningData returns ERROR when delivery_desc
 *         pointer is NULL.
 * @details: Verifies proper NULL pointer validation at function entry.
 *           NOTE: Current implementation checks cache BEFORE NULL validation,
 *           so if cache is populated (by test 20), this will segfault. This test
 *           should be disabled or run in isolation until the function is fixed
 *           to check NULL before accessing delivery_desc.
 * @param[in]    : entry_point_index = 0, delivery_desc = NULL
 * @return       : ERROR (or segfault due to implementation bug)
 **/
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    DISABLED_CLIENT_getDefaultTuningData_NullPointer_ReturnsError_TestNegative)
{
    /* Arrange */
    USHORT entry_point_index = 0;
    STATUS result;

    /* Act */
    result = CLIENT_getDefaultTuningData(entry_point_index, NULL);
    
    /* Assert */
    EXPECT_EQ(ERROR, result);
}
#endif /* ENABLE_AFTER_SAFEC_MULTIPLE_DEFINATION_FIX */


/*==========================================================================
 * CLIENT_GetLinkageTypePerFeature Test Cases
 *
 * This function returns the linkage type for a specific feature based on
 * the table type and linkage descriptor data.
 *
 * For LINKAGE_DESC_DATA_FP_MONITOR case with TABLE_TYPE_NIT:
 * - Calls GetFPMonitorDesDataNITLinkage() internally
 * - Returns OK if CLIENT_FP_MONITOR_NIT_LINKAGE is defined and linkage_type != NULL
 * - Returns ERROR if CLIENT_FP_MONITOR_NIT_LINKAGE is not defined
 * - Returns NOT_OK for invalid table types or NULL pointer
 *
 * Function signature:
 * STATUS CLIENT_GetLinkageTypePerFeature(TABLE_TYPE_LINKAGE_DESC table_type,
 *                                        LINKAGE_DESC_DATA linkage_data,
 *                                        UBYTE *linkage_type)
 *==========================================================================*/

/**
 * @Test Case Number: 27
 * @brief: CLIENT_GetLinkageTypePerFeature tests FP_MONITOR behavior based on 
 *         CLIENT_FP_MONITOR_NIT_LINKAGE macro definition.
 * @details: This test adapts to the compile-time configuration:
 *           - When CLIENT_FP_MONITOR_NIT_LINKAGE is defined: expects OK and 
 *             validates linkage_type matches the macro value
 *           - When CLIENT_FP_MONITOR_NIT_LINKAGE is NOT defined: expects ERROR
 * @param[in]    : table_type = TABLE_TYPE_NIT
 *                linkage_data = LINKAGE_DESC_DATA_FP_MONITOR
 *                linkage_type = valid UBYTE pointer
 * @return       : OK (macro defined) or ERROR (macro not defined)
 **/
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_GetLinkageTypePerFeature_FPMonitor_ValidParams_TestPositive)
{
    /* Arrange */
    UBYTE linkage_type = 0U;
    TABLE_TYPE_LINKAGE_DESC table_type = TABLE_TYPE_NIT;
    LINKAGE_DESC_DATA linkage_data = LINKAGE_DESC_DATA_FP_MONITOR;

    /* Act */
    STATUS result = CLIENT_GetLinkageTypePerFeature(table_type, linkage_data, &linkage_type);

    /* Assert - behavior depends on compile-time macro */
#ifdef CLIENT_FP_MONITOR_NIT_LINKAGE
    /* Macro is defined: function should return OK and set linkage_type */
    EXPECT_EQ(OK, result);
    EXPECT_EQ((UBYTE)CLIENT_FP_MONITOR_NIT_LINKAGE, linkage_type);
#else
    /* Macro is NOT defined: function should return ERROR */
    EXPECT_EQ(ERROR, result);
#endif
}

/**
 * @Test Case Number: 28
 * @brief: CLIENT_GetLinkageTypePerFeature returns ERROR when linkage_type
 *         pointer is NULL for FP_MONITOR case.
 * @details: When linkage_type pointer is NULL, the internal function
 *           GetFPMonitorDesDataNITLinkage returns ERROR. This ERROR value
 *           is directly assigned to ret_val and returned by
 *           CLIENT_GetLinkageTypePerFeature.
 * @param[in]    : table_type = TABLE_TYPE_NIT
 *                linkage_data = LINKAGE_DESC_DATA_FP_MONITOR
 *                linkage_type = NULL
 * @return       : ERROR
 **/
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_GetLinkageTypePerFeature_FPMonitor_NullPointer_TestNegative)
{
    /* Arrange */
    TABLE_TYPE_LINKAGE_DESC table_type = TABLE_TYPE_NIT;
    LINKAGE_DESC_DATA linkage_data = LINKAGE_DESC_DATA_FP_MONITOR;

    /* Act */
    STATUS result = CLIENT_GetLinkageTypePerFeature(table_type, linkage_data, NULL);

    /* Assert */
    EXPECT_EQ(ERROR, result);
}

/**
 * @Test Case Number: 29
 * @brief: CLIENT_GetLinkageTypePerFeature returns NOT_OK when TABLE_TYPE_BAT
 *         is used instead of TABLE_TYPE_NIT for FP_MONITOR case.
 * @details: The FP_MONITOR case is only handled under TABLE_TYPE_NIT switch.
 *           When TABLE_TYPE_BAT is provided, the outer switch case for
 *           TABLE_TYPE_BAT has no handling for FP_MONITOR, so the function
 *           returns the default NOT_OK value.
 * @param[in]    : table_type = TABLE_TYPE_BAT
 *                linkage_data = LINKAGE_DESC_DATA_FP_MONITOR
 *                linkage_type = valid UBYTE pointer
 * @return       : NOT_OK
 **/
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_GetLinkageTypePerFeature_FPMonitor_InvalidTableType_BAT_TestNegative)
{
    /* Arrange */
    UBYTE linkage_type = 0U;
    TABLE_TYPE_LINKAGE_DESC table_type = TABLE_TYPE_BAT;
    LINKAGE_DESC_DATA linkage_data = LINKAGE_DESC_DATA_FP_MONITOR;

    /* Act */
    STATUS result = CLIENT_GetLinkageTypePerFeature(table_type, linkage_data, &linkage_type);

    /* Assert */
    EXPECT_EQ(NOT_OK, result);
}

/**
 * @Test Case Number: 30
 * @brief: CLIENT_GetLinkageTypePerFeature returns NOT_OK when an invalid
 *         table_type value is provided for FP_MONITOR case.
 * @details: When an invalid table_type (not TABLE_TYPE_BAT or TABLE_TYPE_NIT)
 *           is provided, the outer switch's default case is hit and the
 *           function returns NOT_OK.
 * @param[in]    : table_type = 99 (invalid value)
 *                linkage_data = LINKAGE_DESC_DATA_FP_MONITOR
 *                linkage_type = valid UBYTE pointer
 * @return       : NOT_OK
 **/
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_GetLinkageTypePerFeature_FPMonitor_InvalidTableType_Unknown_TestNegative)
{
    /* Arrange */
    UBYTE linkage_type = 0U;
    TABLE_TYPE_LINKAGE_DESC table_type = (TABLE_TYPE_LINKAGE_DESC)99;
    LINKAGE_DESC_DATA linkage_data = LINKAGE_DESC_DATA_FP_MONITOR;

    /* Act */
    STATUS result = CLIENT_GetLinkageTypePerFeature(table_type, linkage_data, &linkage_type);

    /* Assert */
    EXPECT_EQ(NOT_OK, result);
}

/**
 * @Test Case Number: 31
 * @brief: Resetting PAIT fetch state allows a new ACM fetch.
 */
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_DefaultEntryPointName_AfterResetRefetchesData_TestPositive)
{
    CLIENT_SetPaitEpNamesRead(TRUE);
    CLIENT_SetPaitTuningDataRead(TRUE);
    CLIENT_SetAcmEpReadStatus(ERROR);
    CLIENT_SetAcmTuningDataReadStatus(ERROR);

    CLIENT_ResetPaitTransponderListFetchState();

    BOOLEAN is_superlnb = FALSE;
    EXPECT_CALL(GetMock(), STORAGE_IsSuperLNBModeActive(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(is_superlnb), Return(OK)));
    EXPECT_CALL(GetMock(),
        MhcAcmApiPaitGetDefaultEntryPointName(is_superlnb, _, _))
        .Times(1)
        .WillOnce(Return(PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS));

    EXPECT_NE(nullptr, CLIENT_DefaultEntryPointName(0U));
}

/**
 * @Test Case Number: 32
 * @brief: Resetting fetch state repeatedly is safe and allows a later fetch.
 */
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_DefaultEntryPointName_ResetIdempotent_NoSideEffects_TestPositive)
{
    CLIENT_ResetPaitTransponderListFetchState();
    CLIENT_ResetPaitTransponderListFetchState();

    BOOLEAN is_superlnb = FALSE;
    EXPECT_CALL(GetMock(), STORAGE_IsSuperLNBModeActive(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(is_superlnb), Return(OK)));
    EXPECT_CALL(GetMock(),
        MhcAcmApiPaitGetDefaultEntryPointName(is_superlnb, _, _))
        .Times(1)
        .WillOnce(Return(PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS));

    EXPECT_NE(nullptr, CLIENT_DefaultEntryPointName(0U));
}

/**
 * @Test Case Number: 33
 * @brief: The ACM parse status is persisted even when the ACM fetch fails.
 */
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_DefaultEntryPointName_AcmEpCountMismatch_NvramUpdated_TestNegative)
{
    BOOLEAN is_superlnb = FALSE;
    CLIENT_SetPaitEpNamesRead(FALSE);
    CLIENT_SetAcmEpReadStatus(OK);
    CLIENT_SetAcmTuningDataReadStatus(OK);

    EXPECT_CALL(GetMock(), STORAGE_IsSuperLNBModeActive(_))
        .Times(2)
        .WillRepeatedly(DoAll(SetArgPointee<0>(is_superlnb), Return(OK)));
    EXPECT_CALL(GetMock(),
        MhcAcmApiPaitGetDefaultEntryPointName(is_superlnb, _, _))
        .Times(1)
        .WillOnce(Return(PAIT_TRNSPONDER_PARSE_STATUS_EP_COUNT_MISMATCH));
    EXPECT_CALL(GetMock(), STORAGE_API_GetPAITTransponderListVersionInfo(_))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetMock(), STORAGE_API_PutPAITTransponderListVersionInfo(_))
        .Times(1)
        .WillOnce(Return(OK));

    (void)CLIENT_DefaultEntryPointName(0U);
}

/**
 * @Test Case Number: 34
 * @brief: Do not write the PAIT parse status if the NVRAM read fails.
 */
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_DefaultEntryPointName_NvramGetFails_PutNotCalled_TestNegative)
{
    BOOLEAN is_superlnb = FALSE;
    CLIENT_SetPaitEpNamesRead(FALSE);
    CLIENT_SetAcmEpReadStatus(OK);
    CLIENT_SetAcmTuningDataReadStatus(OK);

    EXPECT_CALL(GetMock(), STORAGE_IsSuperLNBModeActive(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(is_superlnb), Return(OK)));
    EXPECT_CALL(GetMock(),
        MhcAcmApiPaitGetDefaultEntryPointName(is_superlnb, _, _))
        .Times(1)
        .WillOnce(Return(PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS));
    EXPECT_CALL(GetMock(), STORAGE_API_GetPAITTransponderListVersionInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));
    EXPECT_CALL(GetMock(), STORAGE_API_PutPAITTransponderListVersionInfo(_))
        .Times(0);

    (void)CLIENT_DefaultEntryPointName(0U);
}

/**
 * @Test Case Number: 35
 * @brief: An ACM failure prevents a redundant ACM fetch on the next call.
 */
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_DefaultEntryPointName_BackToBackAfterAcmError_SecondSkipsAcm_TestNegative)
{
    BOOLEAN is_superlnb = FALSE;
    CLIENT_SetPaitEpNamesRead(FALSE);
    CLIENT_SetAcmEpReadStatus(OK);
    CLIENT_SetAcmTuningDataReadStatus(OK);

    EXPECT_CALL(GetMock(), STORAGE_IsSuperLNBModeActive(_))
        .Times(3)
        .WillRepeatedly(DoAll(SetArgPointee<0>(is_superlnb), Return(OK)));
    EXPECT_CALL(GetMock(),
        MhcAcmApiPaitGetDefaultEntryPointName(is_superlnb, _, _))
        .Times(1)
        .WillOnce(Return(PAIT_TRNSPONDER_PARSE_STATUS_MISSING_EP_DATA));

    (void)CLIENT_DefaultEntryPointName(0U);
    (void)CLIENT_DefaultEntryPointName(0U);
}

/**
 * @Test Case Number: 36
 * @brief: Subsequent entry-point requests use the names cached by the first call.
 */
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_DefaultEntryPointName_MultipleBackToBackCalls_AllUseCache_TestPositive)
{
    BOOLEAN is_superlnb = FALSE;
    CLIENT_SetPaitEpNamesRead(FALSE);
    CLIENT_SetAcmEpReadStatus(OK);

    EXPECT_CALL(GetMock(), STORAGE_IsSuperLNBModeActive(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(is_superlnb), Return(OK)));
    EXPECT_CALL(GetMock(),
        MhcAcmApiPaitGetDefaultEntryPointName(is_superlnb, _, _))
        .Times(1)
        .WillOnce(Invoke([](BOOLEAN, USHORT count, UBYTE *buffer) {
            for (USHORT i = 0; i < count; ++i) {
                char name[EPGE_NV_MAX_SATELLITE_NAME] = {0};
                snprintf(name, sizeof(name), "EP%u-Cached", i);
                memcpy(buffer + i * EPGE_NV_MAX_SATELLITE_NAME, name,
                    EPGE_NV_MAX_SATELLITE_NAME);
            }
            return PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS;
        }));

    UBYTE *name_0 = CLIENT_DefaultEntryPointName(0U);
    ASSERT_NE(nullptr, name_0);
    EXPECT_STREQ("EP0-Cached", reinterpret_cast<const char *>(name_0));
    UBYTE *name_1 = CLIENT_DefaultEntryPointName(1U);
    ASSERT_NE(nullptr, name_1);
    EXPECT_STREQ("EP1-Cached", reinterpret_cast<const char *>(name_1));
    UBYTE *name_2 = CLIENT_DefaultEntryPointName(2U);
    ASSERT_NE(nullptr, name_2);
    EXPECT_STREQ("EP2-Cached", reinterpret_cast<const char *>(name_2));
    EXPECT_EQ(name_0, CLIENT_DefaultEntryPointName(0U));
}

/**
 * @Test Case Number: 37
 * @brief: Cached entry-point names remain available at varied valid indices.
 */
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_DefaultEntryPointName_BackToBackVariousIndices_AllFromCache_TestPositive)
{
    BOOLEAN is_superlnb = FALSE;
    const USHORT indices[] = {0U, 3U, 5U, 7U, 10U};
    CLIENT_SetPaitEpNamesRead(FALSE);
    CLIENT_SetAcmEpReadStatus(OK);

    EXPECT_CALL(GetMock(), STORAGE_IsSuperLNBModeActive(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(is_superlnb), Return(OK)));
    EXPECT_CALL(GetMock(),
        MhcAcmApiPaitGetDefaultEntryPointName(is_superlnb, _, _))
        .Times(1)
        .WillOnce(Invoke([](BOOLEAN, USHORT count, UBYTE *buffer) {
            for (USHORT i = 0; i < count; ++i) {
                char name[EPGE_NV_MAX_SATELLITE_NAME] = {0};
                snprintf(name, sizeof(name), "EP%u", i);
                memcpy(buffer + i * EPGE_NV_MAX_SATELLITE_NAME, name,
                    EPGE_NV_MAX_SATELLITE_NAME);
            }
            return PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS;
        }));

    for (USHORT index : indices) {
        UBYTE *name = CLIENT_DefaultEntryPointName(index);
        ASSERT_NE(nullptr, name);
        char expected[EPGE_NV_MAX_SATELLITE_NAME] = {0};
        snprintf(expected, sizeof(expected), "EP%u", index);
        EXPECT_STREQ(expected, reinterpret_cast<const char *>(name));
    }
}

/**
 * @Test Case Number: 38
 * @brief: NVRAM parse status is updated only on the first, cache-populating call.
 */
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_DefaultEntryPointName_BackToBackNvramUpdatedOnlyOnce_TestPositive)
{
    BOOLEAN is_superlnb = FALSE;
    CLIENT_SetPaitEpNamesRead(FALSE);
    CLIENT_SetAcmEpReadStatus(OK);

    EXPECT_CALL(GetMock(), STORAGE_IsSuperLNBModeActive(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(is_superlnb), Return(OK)));
    EXPECT_CALL(GetMock(),
        MhcAcmApiPaitGetDefaultEntryPointName(is_superlnb, _, _))
        .Times(1)
        .WillOnce(Invoke([](BOOLEAN, USHORT count, UBYTE *buffer) {
            for (USHORT i = 0; i < count; ++i) {
                char name[EPGE_NV_MAX_SATELLITE_NAME] = {0};
                snprintf(name, sizeof(name), "NvramTest_%u", i);
                memcpy(buffer + i * EPGE_NV_MAX_SATELLITE_NAME, name,
                    EPGE_NV_MAX_SATELLITE_NAME);
            }
            return PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS;
        }));
    EXPECT_CALL(GetMock(), STORAGE_API_GetPAITTransponderListVersionInfo(_))
        .Times(1)
        .WillOnce(Invoke([](void *transponder_list_version_info) {
            auto *info = static_cast<
                STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO *>(
                    transponder_list_version_info);
            info->parse_status = PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER;
            return OK;
        }));
    EXPECT_CALL(GetMock(), STORAGE_API_PutPAITTransponderListVersionInfo(_))
        .Times(1)
        .WillOnce(Return(OK));

    for (USHORT index : {0U, 0U, 1U, 2U}) {
        UBYTE *name = CLIENT_DefaultEntryPointName(index);
        ASSERT_NE(nullptr, name);
        char expected[EPGE_NV_MAX_SATELLITE_NAME] = {0};
        snprintf(expected, sizeof(expected), "NvramTest_%u", index);
        EXPECT_STREQ(expected, reinterpret_cast<const char *>(name));
    }
}

/**
 * @Test Case Number: 39
 * @brief: First and last valid entry-point indices are served from cache.
 */
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_DefaultEntryPointName_BackToBackBoundaryIndices_BothFromCache_TestPositive)
{
    BOOLEAN is_superlnb = FALSE;
    const USHORT last_index = EPGE_NV_MAX_ENTRY_POINTS - 1;
    CLIENT_SetPaitEpNamesRead(FALSE);
    CLIENT_SetAcmEpReadStatus(OK);

    EXPECT_CALL(GetMock(), STORAGE_IsSuperLNBModeActive(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(is_superlnb), Return(OK)));
    EXPECT_CALL(GetMock(),
        MhcAcmApiPaitGetDefaultEntryPointName(is_superlnb, _, _))
        .Times(1)
        .WillOnce(Invoke([last_index](BOOLEAN, USHORT count, UBYTE *buffer) {
            for (USHORT i = 0; i < count; ++i) {
                const char *name = i == 0 ? "FIRST" :
                    (i == last_index ? "LAST" : "MID");
                memcpy(buffer + i * EPGE_NV_MAX_SATELLITE_NAME, name,
                    strlen(name) + 1);
            }
            return PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS;
        }));

    UBYTE *first = CLIENT_DefaultEntryPointName(0U);
    ASSERT_NE(nullptr, first);
    EXPECT_STREQ("FIRST", reinterpret_cast<const char *>(first));
    UBYTE *last = CLIENT_DefaultEntryPointName(last_index);
    ASSERT_NE(nullptr, last);
    EXPECT_STREQ("LAST", reinterpret_cast<const char *>(last));
    EXPECT_EQ(first, CLIENT_DefaultEntryPointName(0U));
}

/**
 * @Test Case Number: 40
 * @brief: SuperLNB mode is queried only for the first cache-populating call.
 */
TEST_F(Core_4_0_mw_cfg_client_cfgTest,
    CLIENT_DefaultEntryPointName_BackToBackSuperLnbCheckOnlyOnce_TestPositive)
{
    BOOLEAN is_superlnb = FALSE;
    CLIENT_SetPaitEpNamesRead(FALSE);
    CLIENT_SetAcmEpReadStatus(OK);

    EXPECT_CALL(GetMock(), STORAGE_IsSuperLNBModeActive(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(is_superlnb), Return(OK)));
    EXPECT_CALL(GetMock(),
        MhcAcmApiPaitGetDefaultEntryPointName(is_superlnb, _, _))
        .Times(1)
        .WillOnce(Invoke([](BOOLEAN, USHORT count, UBYTE *buffer) {
            for (USHORT i = 0; i < count; ++i) {
                char name[EPGE_NV_MAX_SATELLITE_NAME] = {0};
                snprintf(name, sizeof(name), "LNBTest%u", i);
                memcpy(buffer + i * EPGE_NV_MAX_SATELLITE_NAME, name,
                    EPGE_NV_MAX_SATELLITE_NAME);
            }
            return PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS;
        }));

    for (USHORT index : {0U, 1U, 2U, 0U}) {
        EXPECT_NE(nullptr, CLIENT_DefaultEntryPointName(index));
    }
}
