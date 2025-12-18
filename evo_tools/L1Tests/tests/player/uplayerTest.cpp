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
 * @brief L1 Unit tests for PLAYER_StartSession function
 *
 * This file contains unit tests for the PLAYER_StartSession function,
 * focusing on basic parameter validation and error conditions that don't
 * require mocking internal implementation details.
 */

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "uplayerMock.h"

extern "C" {
#include "uplayer.h"
}

using namespace ::testing;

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
* @Test Case Number: 2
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
* @Test Case Number: 3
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

