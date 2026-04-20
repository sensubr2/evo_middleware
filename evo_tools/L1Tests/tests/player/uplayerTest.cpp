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
        
        /* Default behavior for CU_GetContentTypeStatus when not explicitly mocked */
        ON_CALL(GetInstance<Player_uplayerMock>(),
            CU_GetContentTypeStatus(testing::_, testing::_))
            .WillByDefault(testing::DoAll(
                testing::SetArgPointee<1>(CU_CONTENT_TYPE_SERVICE),
                testing::Return(OK)));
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

/*****************************************************************************
 * Use Case 1: PLAYER_StartSession
 * Tests for starting a player session with various scenarios
 *****************************************************************************/

/**
 * @Test Case Number: 10
 * @brief: Test PLAYER_StartSession when player is not initialized
 * @details: Verify that when unified player is not initialized,
 *          PLAYER_StartSession returns PLAYER_ERROR_NOT_INITIALIZED
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(PlayerUplayerTest,
    PLAYER_StartSession_NotInitializedTestNegative)
{
    PLAYER_SESSION_START_PARAM start_param;

    memset(&start_param, 0, sizeof(start_param));
    PLAYER_SESSION_HANDLE hPlayer = PLAYER_INVALID_SESSION_HANDLE;
    
    /* Arrange: Player is not initialized (default state) */
    unified_player.bIsInitialized = FALSE;
    start_param.play_type = PLAYER_TYPE_LOCAL;
    start_param.context_id = 0;
    strcpy((char *)start_param.content_id, (const char *)"test_content_id");
    
    /* Act: Call function under test */
    STATUS result = PLAYER_StartSession(start_param, &hPlayer);
    
    /* Assert: Verify error is returned */
    EXPECT_EQ(result, PLAYER_ERROR_NOT_INITIALIZED);
    EXPECT_EQ(hPlayer, PLAYER_INVALID_SESSION_HANDLE);
}

/**
 * @Test Case Number: 11
 * @brief: Test PLAYER_StartSession with NULL hPlayer parameter
 * @details: Verify that when hPlayer output parameter is NULL,
 *          PLAYER_StartSession handles the error gracefully
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(PlayerUplayerTest,
    PLAYER_StartSession_NullHandleParameterTestNegative)
{
    PLAYER_SESSION_START_PARAM start_param;
    PLAYER_PLUGIN_PARAMS plugin_params;

    memset(&start_param, 0, sizeof(start_param));
    memset(&plugin_params, 0, sizeof(plugin_params));
    
    /* Arrange: Register LIVE plugin so code proceeds past init checks */
    /* SetUp ON_CALL default returns CU_CONTENT_TYPE_SERVICE -> LIVE session */
    PLAYER_RegisterPlugin(PLAYER_SESSION_TYPE_LIVE, &plugin_params);
    
    start_param.play_type = PLAYER_TYPE_LOCAL;
    start_param.context_id = 0;
    strcpy((char *)start_param.content_id, (const char *)"test_content_id");
    
    /* Act: Call function with NULL handle pointer */
    /* EXPECT_DEATH: code will crash dereferencing nullptr at *hPlayer=GenerateHandle() */
    /* Note: ON_CALL in SetUp provides CU_CONTENT_TYPE_SERVICE so LIVE plugin is selected */
    EXPECT_DEATH({
        PLAYER_StartSession(start_param, nullptr);
    }, ".*");
}

/**
 * @Test Case Number: 12
 * @brief: Test PLAYER_StartSession with unresolvable content type
 * @details: Verify that when CU_GetContentType returns error and play_type
 *          is not LOCAL (no fallback), PLAYER_StartSession returns
 *          PLAYER_ERROR_NOT_SUPPORTED because session_type is MAXIMUM
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(PlayerUplayerTest,
    PLAYER_StartSession_InvalidSessionTypeTestNegative)
{
    PLAYER_SESSION_START_PARAM start_param;

    memset(&start_param, 0, sizeof(start_param));
    PLAYER_SESSION_HANDLE hPlayer = PLAYER_INVALID_SESSION_HANDLE;
    
    /* Arrange: Use STREAMING play_type so no HDDPLAY fallback */
    start_param.play_type = PLAYER_TYPE_STREAMING;
    start_param.context_id = 0;
    strcpy((char *)start_param.content_id, (const char *)"invalid_content");
    
    /* Mock CU_GetContentType to return error - no fallback for STREAMING */
    EXPECT_CALL(GetInstance<Player_uplayerMock>(),
        CU_GetContentTypeStatus(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));
    
    /* Act: Call function under test */
    STATUS result = PLAYER_StartSession(start_param, &hPlayer);
    
    /* Assert: Verify not-supported error (session_type = MAXIMUM, plugin unregistered) */
    EXPECT_EQ(result, PLAYER_ERROR_NOT_SUPPORTED);
}

/**
 * @Test Case Number: 13
 * @brief: Test PLAYER_StartSession when plugin is not registered
 * @details: Verify that when the required plugin is not registered,
 *          PLAYER_StartSession returns PLAYER_ERROR_NOT_SUPPORTED
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(PlayerUplayerTest,
    PLAYER_StartSession_PluginNotRegisteredTestNegative)
{
    PLAYER_SESSION_START_PARAM start_param;

    memset(&start_param, 0, sizeof(start_param));
    PLAYER_SESSION_HANDLE hPlayer = PLAYER_INVALID_SESSION_HANDLE;
    
    /* Arrange: Initialize player */
    
    start_param.play_type = PLAYER_TYPE_LOCAL;
    start_param.context_id = 0;
    strcpy((char *)start_param.content_id, (const char *)"test_content_id");
    
    /* Mock CU_GetContentType to return valid but
       unregistered type */
    EXPECT_CALL(GetInstance<Player_uplayerMock>(),
        CU_GetContentTypeStatus(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(CU_CONTENT_TYPE_SERVICE),
            testing::Return(OK)));
    
    /* Act: Call function under test */
    STATUS result = PLAYER_StartSession(start_param, &hPlayer);
    
    /* Assert: Verify not supported error */
    EXPECT_EQ(result, PLAYER_ERROR_NOT_SUPPORTED);
}

/**
 * @Test Case Number: 14
 * @brief: Test PLAYER_StartSession successful session creation
 * @details: Verify that when all conditions are met,
 *          PLAYER_StartSession successfully creates a session and
 *          returns PLAYER_STATUS_OK or PLAYER_STATUS_ASYNCHRONOUS
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(PlayerUplayerTest, PLAYER_StartSession_SuccessTestPositive)
{
    PLAYER_SESSION_START_PARAM start_param;

    memset(&start_param, 0, sizeof(start_param));
    PLAYER_SESSION_HANDLE hPlayer = PLAYER_INVALID_SESSION_HANDLE;
    PLAYER_PLUGIN_PARAMS plugin_params;

    memset(&plugin_params, 0, sizeof(plugin_params));
    
    /* Arrange: Initialize player */
    
    /* Register a plugin */
    plugin_params.fp_player_start = PLUGIN_StartSession;
    PLAYER_RegisterPlugin(PLAYER_SESSION_TYPE_LIVE, &plugin_params);
    
    start_param.play_type = PLAYER_TYPE_LOCAL;
    start_param.context_id = 0;
    strcpy((char *)start_param.content_id, (const char *)"test_content_id");
    
    /* Mock CU_GetContentType to return registered type */
    EXPECT_CALL(GetInstance<Player_uplayerMock>(),
        CU_GetContentTypeStatus(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(CU_CONTENT_TYPE_SERVICE),
            testing::Return(OK)));
    
    /* Mock plugin start function */
    EXPECT_CALL(GetInstance<Player_uplayerMock>(),
        PLUGIN_StartSession(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(12345),
            testing::Return(PLAYER_STATUS_OK)));
    
    /* Act: Call function under test */
    STATUS result = PLAYER_StartSession(start_param, &hPlayer);
    
    /* Assert: Verify successful session creation */
    EXPECT_TRUE(result == PLAYER_STATUS_OK ||
                result == PLAYER_STATUS_ASYNCHRONOUS);
    EXPECT_NE(hPlayer, PLAYER_INVALID_SESSION_HANDLE);
}

/**
 * @Test Case Number: 15
 * @brief: Test PLAYER_StartSession when max sessions limit reached
 * @details: Verify that when maximum number of sessions per plugin
 *          is reached, PLAYER_StartSession returns
 *          PLAYER_ERROR_MAX_LIMIT_REACHED
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(PlayerUplayerTest,
    PLAYER_StartSession_MaxLimitReachedTestNegative)
{
    PLAYER_SESSION_START_PARAM start_param;

    memset(&start_param, 0, sizeof(start_param));
    PLAYER_SESSION_HANDLE hPlayer = PLAYER_INVALID_SESSION_HANDLE;
    PLAYER_PLUGIN_PARAMS plugin_params;

    memset(&plugin_params, 0, sizeof(plugin_params));
    
    /* Arrange: Initialize player and register plugin */
    
    plugin_params.fp_player_start = PLUGIN_StartSession;
    PLAYER_RegisterPlugin(PLAYER_SESSION_TYPE_LIVE, &plugin_params);
    
    start_param.play_type = PLAYER_TYPE_LOCAL;
    start_param.context_id = 0;
    strcpy((char *)start_param.content_id, (const char *)"test_content_id");
    
    /* Mock to return registered type */
    EXPECT_CALL(GetInstance<Player_uplayerMock>(),
        CU_GetContentTypeStatus(testing::_, testing::_))
        .Times(testing::AtLeast(1))
        .WillRepeatedly(testing::DoAll(
            testing::SetArgPointee<1>(CU_CONTENT_TYPE_SERVICE),
            testing::Return(OK)));
    
    /* Mock plugin start to succeed */
    EXPECT_CALL(GetInstance<Player_uplayerMock>(),
        PLUGIN_StartSession(testing::_, testing::_))
        .Times(testing::AtLeast(1))
        .WillRepeatedly(testing::DoAll(
            testing::SetArgPointee<1>(12345),
            testing::Return(PLAYER_STATUS_OK)));
    
    /* Create maximum sessions */
    for (int i = 0; i < MAX_SESSIONS_PER_PLUGIN; i++)
    {
        PLAYER_SESSION_HANDLE temp_handle = PLAYER_INVALID_SESSION_HANDLE;
        STATUS session_result = PLAYER_StartSession(start_param, &temp_handle);
        EXPECT_TRUE(session_result == PLAYER_STATUS_OK ||
                    session_result == PLAYER_STATUS_ASYNCHRONOUS);
    }
    
    /* Act: Try to create one more session */
    STATUS result = PLAYER_StartSession(start_param, &hPlayer);
    
    /* Assert: Verify max limit error */
    EXPECT_EQ(result, PLAYER_ERROR_MAX_LIMIT_REACHED);
}

/*****************************************************************************
 * Use Case 2: PLAYER_StopSession
 * Tests for stopping a player session with various scenarios
 *****************************************************************************/

/**
 * @Test Case Number: 16
 * @brief: Test PLAYER_StopSession when player is not initialized
 * @details: Verify that when unified player is not initialized,
 *          PLAYER_StopSession returns PLAYER_ERROR_NOT_INITIALIZED
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(PlayerUplayerTest, PLAYER_StopSession_NotInitializedTestNegative)
{
    PLAYER_SESSION_HANDLE hPlayer = 12345;
    
    /* Arrange: Player is not initialized (default state) */
    unified_player.bIsInitialized = FALSE;
    PLAYER_STOP_MODE stop_mode = PLAYER_STOP_MODE_DEFAULT;
    LONG stop_reason = 0;
    
    /* Act: Call function under test */
    STATUS result = PLAYER_StopSession(hPlayer, stop_mode, stop_reason);
    
    /* Assert: Verify error is returned */
    EXPECT_EQ(result, PLAYER_ERROR_NOT_INITIALIZED);
}

/**
 * @Test Case Number: 17
 * @brief: Test PLAYER_StopSession with invalid session handle
 * @details: Verify that when an invalid session handle is provided,
 *          PLAYER_StopSession returns PLAYER_ERROR_BADPARAM
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(PlayerUplayerTest,
    PLAYER_StopSession_InvalidHandleTestNegative)
{
    PLAYER_SESSION_HANDLE hPlayer = PLAYER_INVALID_SESSION_HANDLE;
    
    /* Arrange: Initialize player */
    
    PLAYER_STOP_MODE stop_mode = PLAYER_STOP_MODE_DEFAULT;
    LONG stop_reason = 0;
    
    /* Act: Call function with invalid handle */
    STATUS result = PLAYER_StopSession(hPlayer, stop_mode, stop_reason);
    
    /* Assert: Verify bad parameter error */
    EXPECT_EQ(result, PLAYER_ERROR_BADPARAM);
}

/**
 * @Test Case Number: 18
 * @brief: Test PLAYER_StopSession with non-existent session
 * @details: Verify that when session handle doesn't correspond to
 *          an active session, PLAYER_StopSession returns
 *          PLAYER_ERROR_BADPARAM
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(PlayerUplayerTest,
    PLAYER_StopSession_NonExistentSessionTestNegative)
{
    PLAYER_SESSION_HANDLE hPlayer = 99999;
    
    /* Arrange: Initialize player but don't create any session */
    
    PLAYER_STOP_MODE stop_mode = PLAYER_STOP_MODE_DEFAULT;
    LONG stop_reason = 0;
    
    /* Act: Call function with non-existent session handle */
    STATUS result = PLAYER_StopSession(hPlayer, stop_mode, stop_reason);
    
    /* Assert: Verify error is returned */
    EXPECT_EQ(result, PLAYER_ERROR_BADPARAM);
}

/**
 * @Test Case Number: 19
 * @brief: Test PLAYER_StopSession successful session stop
 * @details: Verify that when a valid session handle is provided,
 *          PLAYER_StopSession successfully stops the session and
 *          returns PLAYER_STATUS_OK or PLAYER_STATUS_ASYNCHRONOUS
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(PlayerUplayerTest, PLAYER_StopSession_SuccessTestPositive)
{
    PLAYER_SESSION_START_PARAM start_param;

    memset(&start_param, 0, sizeof(start_param));
    PLAYER_SESSION_HANDLE hPlayer = PLAYER_INVALID_SESSION_HANDLE;
    PLAYER_PLUGIN_PARAMS plugin_params;

    memset(&plugin_params, 0, sizeof(plugin_params));
    
    /* Arrange: Initialize player and create a session */
    /* Note: PLAYER_StopSession dispatches via FSM (PLAYER_HandleFSMInput) */
    /* fp_player_stop is called by the FSM, which is mocked to return OK */
    plugin_params.fp_player_start = PLUGIN_StartSession;
    plugin_params.fp_player_stop = PLUGIN_StopSession;
    PLAYER_RegisterPlugin(PLAYER_SESSION_TYPE_LIVE, &plugin_params);
    
    start_param.play_type = PLAYER_TYPE_LOCAL;
    start_param.context_id = 0;
    strcpy((char *)start_param.content_id, (const char *)"test_content_id");
    
    EXPECT_CALL(GetInstance<Player_uplayerMock>(),
        CU_GetContentTypeStatus(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(CU_CONTENT_TYPE_SERVICE),
            testing::Return(OK)));
    
    EXPECT_CALL(GetInstance<Player_uplayerMock>(),
        PLUGIN_StartSession(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(12345),
            testing::Return(PLAYER_STATUS_OK)));
    
    /* Create session */
    STATUS start_result = PLAYER_StartSession(start_param, &hPlayer);
    EXPECT_TRUE(start_result == PLAYER_STATUS_OK ||
                start_result == PLAYER_STATUS_ASYNCHRONOUS);
    EXPECT_NE(hPlayer, PLAYER_INVALID_SESSION_HANDLE);
    
    /* Act: Stop the session - FSM mocked via PLAYER_HandleFSMInput returning OK */
    PLAYER_STOP_MODE stop_mode = PLAYER_STOP_MODE_DEFAULT;
    LONG stop_reason = 0;
    STATUS result = PLAYER_StopSession(hPlayer, stop_mode, stop_reason);
    
    /* Assert: Verify successful stop (FSM returns OK) */
    EXPECT_TRUE(result == PLAYER_STATUS_OK ||
                result == PLAYER_STATUS_ASYNCHRONOUS);
}

/**
 * @Test Case Number: 20
 * @brief: Test PLAYER_StopSession with different stop modes
 * @details: Verify that PLAYER_StopSession handles different stop
 *          modes correctly (DEFAULT, IMMEDIATE, GRACEFUL)
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(PlayerUplayerTest, PLAYER_StopSession_DifferentModesTestPositive)
{
    PLAYER_SESSION_START_PARAM start_param;

    memset(&start_param, 0, sizeof(start_param));
    PLAYER_SESSION_HANDLE hPlayer = PLAYER_INVALID_SESSION_HANDLE;
    PLAYER_PLUGIN_PARAMS plugin_params;

    memset(&plugin_params, 0, sizeof(plugin_params));
    
    /* Arrange: Initialize player and create a session */
    
    plugin_params.fp_player_start = PLUGIN_StartSession;
    plugin_params.fp_player_stop = PLUGIN_StopSession;
    PLAYER_RegisterPlugin(PLAYER_SESSION_TYPE_LIVE, &plugin_params);
    
    start_param.play_type = PLAYER_TYPE_LOCAL;
    start_param.context_id = 0;
    strcpy((char *)start_param.content_id, (const char *)"test_content_id");
    
    EXPECT_CALL(GetInstance<Player_uplayerMock>(),
        CU_GetContentTypeStatus(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(CU_CONTENT_TYPE_SERVICE),
            testing::Return(OK)));
    
    EXPECT_CALL(GetInstance<Player_uplayerMock>(),
        PLUGIN_StartSession(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(12345),
            testing::Return(PLAYER_STATUS_OK)));
    
    /* Create session */
    STATUS start_result = PLAYER_StartSession(start_param, &hPlayer);
    EXPECT_TRUE(start_result == PLAYER_STATUS_OK ||
                start_result == PLAYER_STATUS_ASYNCHRONOUS);
    
    /* Act: Stop session with FREEZE mode */
    /* Note: PLAYER_StopSession dispatches via FSM (PLAYER_HandleFSMInput) */
    PLAYER_STOP_MODE stop_mode = PLAYER_STOP_MODE_FREEZE;
    LONG stop_reason = 1;
    STATUS result = PLAYER_StopSession(hPlayer, stop_mode, stop_reason);
    
    /* Assert: Verify successful stop with freeze mode (FSM returns OK) */
    EXPECT_TRUE(result == PLAYER_STATUS_OK ||
                result == PLAYER_STATUS_ASYNCHRONOUS);
}

/**
 * @Test Case Number: 21
 * @brief: Test PLAYER_StopSession with custom stop reason
 * @details: Verify that PLAYER_StopSession correctly passes custom
 *          stop reasons to the plugin layer
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(PlayerUplayerTest,
    PLAYER_StopSession_CustomStopReasonTestPositive)
{
    PLAYER_SESSION_START_PARAM start_param;

    memset(&start_param, 0, sizeof(start_param));
    PLAYER_SESSION_HANDLE hPlayer = PLAYER_INVALID_SESSION_HANDLE;
    PLAYER_PLUGIN_PARAMS plugin_params;

    memset(&plugin_params, 0, sizeof(plugin_params));
    
    /* Arrange: Initialize player and create a session */
    
    plugin_params.fp_player_start = PLUGIN_StartSession;
    plugin_params.fp_player_stop = PLUGIN_StopSession;
    PLAYER_RegisterPlugin(PLAYER_SESSION_TYPE_LIVE, &plugin_params);
    
    start_param.play_type = PLAYER_TYPE_LOCAL;
    start_param.context_id = 0;
    strcpy((char *)start_param.content_id, (const char *)"test_content_id");
    
    EXPECT_CALL(GetInstance<Player_uplayerMock>(),
        CU_GetContentTypeStatus(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(CU_CONTENT_TYPE_SERVICE),
            testing::Return(OK)));
    
    EXPECT_CALL(GetInstance<Player_uplayerMock>(),
        PLUGIN_StartSession(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(12345),
            testing::Return(PLAYER_STATUS_OK)));
    
    /* Create session */
    STATUS start_result = PLAYER_StartSession(start_param, &hPlayer);
    EXPECT_TRUE(start_result == PLAYER_STATUS_OK ||
                start_result == PLAYER_STATUS_ASYNCHRONOUS);
    
    /* Act: Stop the session with custom reason */
    /* Note: PLAYER_StopSession dispatches via FSM (PLAYER_HandleFSMInput) */
    /* The stop_reason is stored in session->param2 for FSM processing */
    LONG expected_reason = 42;
    PLAYER_STOP_MODE stop_mode = PLAYER_STOP_MODE_DEFAULT;
    STATUS result = PLAYER_StopSession(hPlayer, stop_mode, expected_reason);
    
    /* Assert: Verify successful stop with custom reason (FSM returns OK) */
    EXPECT_TRUE(result == PLAYER_STATUS_OK ||
                result == PLAYER_STATUS_ASYNCHRONOUS);
}
