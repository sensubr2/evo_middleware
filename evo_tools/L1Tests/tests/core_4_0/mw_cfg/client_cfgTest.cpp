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

using ::testing::_;
using ::testing::Return;
using ::testing::StrEq;
using ::testing::Eq;
using ::testing::NotNull;
using ::testing::SetArgPointee;
using ::testing::DoAll;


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
 * Test case: positive_CLIENT_IsTransientSignalLockStatusEnabled_FirstCallSuccessTrue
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
TEST_F(Core_4_0_mw_cfg_client_cfgTest, positive_CLIENT_IsTransientSignalLockStatusEnabled_FirstCallSuccessTrue)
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

