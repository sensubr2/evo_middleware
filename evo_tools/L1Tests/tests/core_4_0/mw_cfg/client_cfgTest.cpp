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

// Include client_cfgMock.h which now includes apisvmMock.h for type definitions
#include "compctrlMock.h"
#include "apisvmMock.h"
#include "client_cfgMock.h"
#include "client.h"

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
            // This is critical because CLIENT_IsTransientSignalLockStatusEnabled uses static variables
            // for caching configuration values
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
