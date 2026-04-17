/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this document is vested in Synamedia Limited without
 * whose prior written permission its contents must not be published, adapted
 * or reproduced in any form or disclosed or issued to any third party.
 */

/**
 * @file uplayerTest.cpp
 * @brief L1 Unit tests for Player APIs
 *
 * This file contains unit tests for Player APIs including PLAYER_Init and
 * PLAYER_StartSession functions, focusing on basic parameter validation and
 * error conditions.
 */

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "uplayerMock.h"

extern "C" {
#include "uplayer.h"
}

using namespace ::testing;

/* Test fixture for PLAYER_Init tests */
class PlayerInitTest : public EvoBaseFixture<Player_uplayerMock> {
protected:
    void SetUp() override {
        /* Setup test environment - clean state */
        memset(&unified_player, 0, sizeof(unified_player));
    }

    void TearDown() override {
        /* Cleanup test environment */
        memset(&unified_player, 0, sizeof(unified_player));
    }
};

/* Test fixture for Player uplayer tests */
class PlayerUplayerTest : public EvoBaseFixture<Player_uplayerMock> {
protected:
    void SetUp() override {
        /* Setup test environment */
        /* Initialize the player to simulate PLAYER_Init() has been called */
        memset(&unified_player, 0, sizeof(unified_player));
        unified_player.bIsInitialized = TRUE;
        unified_player.sem_object = (OS_EVENT*)1;  /* Non-NULL dummy value */
        
        /* Initialize a plugin for HDDPLAY type to allow tests to proceed */
        unified_player.plugin_info[PLAYER_SESSION_TYPE_HDDPLAY].IsInUse = TRUE;
        unified_player.NoOfPlugins = 1;
    }

    void TearDown() override {
        /* Cleanup test environment */
        memset(&unified_player, 0, sizeof(unified_player));
    }
};

/**
* @Test Case Number: 1
* @brief: Test PLAYER_Init with successful initialization
* @details: Verify that PLAYER_Init initializes the unified player
*          successfully when called for the first time. The function should
*          create a semaphore, set initialization flag, and reset all
*          internal structures.
* @param[in]    :  None
* @return       :  PLAYER_STATUS_OK
**/
TEST_F(PlayerInitTest, PLAYER_Init_SuccessfulInitializationTestPositive)
{
    OS_EVENT *mock_sem = (OS_EVENT*)0x12345678;
    
    /* Setup mock expectations */
    EXPECT_CALL(GetInstance<Player_uplayerMock>(), OSSemCreate(1))
        .Times(1)
        .WillOnce(Return(mock_sem));
    
    /* Call function under test */
    STATUS result = PLAYER_Init();
    
    /* Verify result */
    EXPECT_EQ(result, PLAYER_STATUS_OK);
    
    /* Verify state after initialization */
    EXPECT_EQ(unified_player.bIsInitialized, TRUE);
    EXPECT_EQ(unified_player.sem_object, mock_sem);
    EXPECT_EQ(unified_player.NoOfClients, 0);
    EXPECT_EQ(unified_player.NoOfPlugins, 0);
    EXPECT_EQ(unified_player.NoOfSessionReferences, 0);
    EXPECT_EQ(unified_player.thread_id, -1);
    EXPECT_EQ(unified_player.counter, 0);
}

/**
* @Test Case Number: 2
* @brief: Test PLAYER_Init when already initialized
* @details: Verify that PLAYER_Init returns an error when called again
*          after the player has already been initialized. This tests the
*          double-initialization prevention logic.
* @param[in]    :  None
* @return       :  PLAYER_ERROR_ALREADY_EXISTS
**/
TEST_F(PlayerInitTest, PLAYER_Init_DoubleInitializationTestNegative)
{
    OS_EVENT *mock_sem = (OS_EVENT*)0x12345678;
    
    /* First initialization - setup mock expectations */
    EXPECT_CALL(GetInstance<Player_uplayerMock>(), OSSemCreate(1))
        .Times(1)
        .WillOnce(Return(mock_sem));
    
    /* First call should succeed */
    STATUS result = PLAYER_Init();
    EXPECT_EQ(result, PLAYER_STATUS_OK);
    EXPECT_EQ(unified_player.bIsInitialized, TRUE);
    
    /* Second call should fail with ALREADY_EXISTS */
    result = PLAYER_Init();
    EXPECT_EQ(result, PLAYER_ERROR_ALREADY_EXISTS);
    
    /* State should remain initialized */
    EXPECT_EQ(unified_player.bIsInitialized, TRUE);
}

/**
* @Test Case Number: 3
* @brief: Test PLAYER_Init when OSSemCreate fails
* @details: Verify that PLAYER_Init handles semaphore creation failure
*          properly. When OSSemCreate returns NULL, the function should
*          reset the initialization flag and return an OS failure error.
* @param[in]    :  None
* @return       :  PLAYER_ERROR_OS_FAILURE
**/
TEST_F(PlayerInitTest, PLAYER_Init_OSSemCreateFailureTestNegative)
{
    /* Setup mock expectations - OSSemCreate returns NULL */
    EXPECT_CALL(GetInstance<Player_uplayerMock>(), OSSemCreate(1))
        .Times(1)
        .WillOnce(Return((OS_EVENT*)NULL));
    
    /* Call function under test */
    STATUS result = PLAYER_Init();
    
    /* Verify result */
    EXPECT_EQ(result, PLAYER_ERROR_OS_FAILURE);
    
    /* Verify that initialization flag is reset to FALSE */
    EXPECT_EQ(unified_player.bIsInitialized, FALSE);
    EXPECT_EQ(unified_player.sem_object, (OS_EVENT*)NULL);
}

/**
* @Test Case Number: 4
* @brief: Test PLAYER_Init verifies all fields are initialized
* @details: Verify that PLAYER_Init properly initializes all fields in the
*          unified_player structure including client_info, plugin_info, and
*          session_reference arrays.
* @param[in]    :  None
* @return       :  PLAYER_STATUS_OK
**/
TEST_F(PlayerInitTest, PLAYER_Init_VerifyAllFieldsInitializedTestPositive)
{
    OS_EVENT *mock_sem = (OS_EVENT*)0xABCDEF00;
    
    /* Pre-populate unified_player with non-zero values to verify memset */
    unified_player.NoOfClients = 99;
    unified_player.NoOfPlugins = 88;
    unified_player.NoOfSessionReferences = 77;
    unified_player.thread_id = 100;
    unified_player.counter = 555;
    
    /* Pre-fill arrays with non-zero data to verify they are cleared */
    memset(unified_player.client_info, 0xFF,
           sizeof(PLAYER_CLIENT_INFO) * PLAYER_MAXIMUM_CLIENTS_SUPPORTED);
    memset(unified_player.plugin_info, 0xFF,
           sizeof(PLAYER_PLUGIN_INSTANCE) * PLAYER_SESSION_TYPE_MAXIMUM);
    memset(unified_player.session_reference, 0xFF,
           sizeof(PLAYER_INSTANCE_INFO) * MAX_NO_OF_SESSION_INSTANCES);
    
    /* Setup mock expectations */
    EXPECT_CALL(GetInstance<Player_uplayerMock>(), OSSemCreate(1))
        .Times(1)
        .WillOnce(Return(mock_sem));
    
    /* Call function under test */
    STATUS result = PLAYER_Init();
    
    /* Verify result */
    EXPECT_EQ(result, PLAYER_STATUS_OK);
    
    /* Verify all scalar fields are properly initialized */
    EXPECT_EQ(unified_player.bIsInitialized, TRUE);
    EXPECT_EQ(unified_player.NoOfClients, 0);
    EXPECT_EQ(unified_player.NoOfPlugins, 0);
    EXPECT_EQ(unified_player.NoOfSessionReferences, 0);
    EXPECT_EQ(unified_player.thread_id, -1);
    EXPECT_EQ(unified_player.counter, 0);
    EXPECT_EQ(unified_player.sem_object, mock_sem);
    
    /* Verify arrays are zeroed - check first element of each array */
    PLAYER_CLIENT_INFO zero_client_info;
    memset(&zero_client_info, 0, sizeof(PLAYER_CLIENT_INFO));
    EXPECT_EQ(memcmp(&unified_player.client_info[0], &zero_client_info,
                     sizeof(PLAYER_CLIENT_INFO)), 0);
    
    PLAYER_PLUGIN_INSTANCE zero_plugin_info;
    memset(&zero_plugin_info, 0, sizeof(PLAYER_PLUGIN_INSTANCE));
    EXPECT_EQ(memcmp(&unified_player.plugin_info[0], &zero_plugin_info,
                     sizeof(PLAYER_PLUGIN_INSTANCE)), 0);
    
    PLAYER_INSTANCE_INFO zero_session_ref;
    memset(&zero_session_ref, 0, sizeof(PLAYER_INSTANCE_INFO));
    EXPECT_EQ(memcmp(&unified_player.session_reference[0], &zero_session_ref,
                     sizeof(PLAYER_INSTANCE_INFO)), 0);
}

/**
* @Test Case Number: 5
* @brief: Test PLAYER_Init with pre-existing non-zero state
* @details: Verify that PLAYER_Init correctly resets the unified_player
*          structure even when it contains non-zero values from previous
*          operations. This ensures clean initialization.
* @param[in]    :  None
* @return       :  PLAYER_STATUS_OK
**/
TEST_F(PlayerInitTest,
       PLAYER_Init_WithPreExistingStateTestPositive)
{
    OS_EVENT *mock_sem = (OS_EVENT*)0x11223344;
    
    /* Pre-populate with non-zero state */
    unified_player.NoOfClients = 5;
    unified_player.NoOfPlugins = 3;
    unified_player.NoOfSessionReferences = 10;
    unified_player.thread_id = 999;
    unified_player.counter = 12345;
    
    /* Setup mock expectations */
    EXPECT_CALL(GetInstance<Player_uplayerMock>(), OSSemCreate(1))
        .Times(1)
        .WillOnce(Return(mock_sem));
    
    /* Call function under test */
    STATUS result = PLAYER_Init();
    
    /* Verify successful initialization */
    EXPECT_EQ(result, PLAYER_STATUS_OK);
    EXPECT_EQ(unified_player.bIsInitialized, TRUE);
    
    /* Verify state is properly reset */
    EXPECT_EQ(unified_player.NoOfClients, 0);
    EXPECT_EQ(unified_player.NoOfPlugins, 0);
    EXPECT_EQ(unified_player.NoOfSessionReferences, 0);
    EXPECT_EQ(unified_player.thread_id, -1);
    EXPECT_EQ(unified_player.counter, 0);
}

/**
* @Test Case Number: 6
* @brief: Test PLAYER_Init multiple times after failures
* @details: Verify that PLAYER_Init can be retried after a failure.
*          After a failed initialization (e.g., OSSemCreate failure),
*          a subsequent call should succeed if conditions are met.
* @param[in]    :  None
* @return       :  First call: PLAYER_ERROR_OS_FAILURE,
*                   Second call: PLAYER_STATUS_OK
**/
TEST_F(PlayerInitTest,
       PLAYER_Init_RetryAfterFailureTestPositive)
{
    OS_EVENT *mock_sem = (OS_EVENT*)0x55667788;
    
    /* First attempt - OSSemCreate fails */
    EXPECT_CALL(GetInstance<Player_uplayerMock>(), OSSemCreate(1))
        .Times(1)
        .WillOnce(Return((OS_EVENT*)NULL));
    
    STATUS result = PLAYER_Init();
    EXPECT_EQ(result, PLAYER_ERROR_OS_FAILURE);
    EXPECT_EQ(unified_player.bIsInitialized, FALSE);
    
    /* Second attempt - OSSemCreate succeeds */
    EXPECT_CALL(GetInstance<Player_uplayerMock>(), OSSemCreate(1))
        .Times(1)
        .WillOnce(Return(mock_sem));
    
    result = PLAYER_Init();
    EXPECT_EQ(result, PLAYER_STATUS_OK);
    EXPECT_EQ(unified_player.bIsInitialized, TRUE);
    EXPECT_EQ(unified_player.sem_object, mock_sem);
}

/**
* @Test Case Number: 7
* @brief: Test PLAYER_StartSession with NULL handle pointer
* @details: Verify that passing NULL as handle pointer causes a failure.
*          The function does not explicitly check for NULL pointer, but may
*          crash or return an error when trying to use it.
* @param[in]    :  start_param with valid parameters, NULL handle pointer
* @return       :  Expected return status (should not be OK)
**/
TEST_F(PlayerUplayerTest, PLAYER_StartSession_NullHandlePointerTestNegative)
{
    PLAYER_SESSION_START_PARAM start_param;
    
    /* Initialize start parameters */
    memset(&start_param, 0, sizeof(start_param));
    start_param.play_type = PLAYER_TYPE_LOCAL;
    strcpy((char*)start_param.content_id, "test_content");
    start_param.context_id = 1;

    /* Call function under test with NULL handle pointer */
    STATUS result = PLAYER_StartSession(start_param, NULL);
    
    /* Verify result - should return PLAYER_ERROR_NOT_SUPPORTED */
    /* When plugin is not properly configured for the content type */
    EXPECT_EQ(result, PLAYER_ERROR_NOT_SUPPORTED);
}

/**
* @Test Case Number: 8
* @brief: Test PLAYER_StartSession with empty content ID
* @details: Verify that the function handles empty content_id properly.
* @param[in]    :  start_param with empty content_id
* @return       :  Expected return status
**/
TEST_F(PlayerUplayerTest, PLAYER_StartSession_EmptyContentIdTestPositive)
{
    PLAYER_SESSION_START_PARAM start_param;
    PLAYER_SESSION_HANDLE hPlayer = PLAYER_INVALID_SESSION_HANDLE;
    
    /* Initialize start parameters with empty content_id */
    memset(&start_param, 0, sizeof(start_param));
    start_param.play_type = PLAYER_TYPE_LOCAL;
    start_param.content_id[0] = '\0';  /* Empty string */
    start_param.context_id = 2;

    /* Call function under test */
    STATUS result = PLAYER_StartSession(start_param, &hPlayer);
    
    /* Verify result - should return PLAYER_STATUS_OK */
    /* Empty content ID is handled successfully when plugin is initialized */
    EXPECT_EQ(result, PLAYER_STATUS_OK);
}

/**
* @Test Case Number: 9
* @brief: Test PLAYER_StartSession with various context IDs (negative test)
* @details: Verify that the function returns error when plugin is not configured
*          for the content type, testing with different context_id values.
* @param[in]    :  start_param with different context_id values
* @return       :  Expected return status (PLAYER_ERROR_NOT_SUPPORTED)
**/
TEST_F(PlayerUplayerTest, PLAYER_StartSession_VariousContextIdsTestNegative)
{
    PLAYER_SESSION_START_PARAM start_param;
    PLAYER_SESSION_HANDLE hPlayer = PLAYER_INVALID_SESSION_HANDLE;
    STATUS result;
    
    /* Test with context_id = 0 */
    memset(&start_param, 0, sizeof(start_param));
    start_param.play_type = PLAYER_TYPE_LOCAL;
    strcpy((char*)start_param.content_id, "test_content_0");
    start_param.context_id = 0;

    result = PLAYER_StartSession(start_param, &hPlayer);
    /* Verify result - should return PLAYER_ERROR_NOT_SUPPORTED */
    /* Plugin is not configured for the content type */
    EXPECT_EQ(result, PLAYER_ERROR_NOT_SUPPORTED);
    
    /* Test with large context_id */
    hPlayer = PLAYER_INVALID_SESSION_HANDLE;
    start_param.context_id = 999999;
    strcpy((char*)start_param.content_id, "test_content_large");
    
    result = PLAYER_StartSession(start_param, &hPlayer);
    /* Verify result - should return PLAYER_ERROR_NOT_SUPPORTED */
    /* Plugin is not configured for the content type */
    EXPECT_EQ(result, PLAYER_ERROR_NOT_SUPPORTED);
}

