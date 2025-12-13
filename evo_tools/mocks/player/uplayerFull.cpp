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
 * uplayerFull.cpp
 * ============================
 *
 * @brief This file contains full mock implementation of PLAYER_StartSession for L1 tests
 */

#include "uplayerMock.h"

/* Global unified_player instance */
UNIFIED_PLAYER_INIFO unified_player = {0};

extern "C" {

/* Simple mock implementation of PLAYER_StartSession for parameter validation tests */
PLAYER_STATUS PLAYER_StartSession(PLAYER_START_PARAMS start_param, PLAYER_SESSION_HANDLE *hPlayer)
{
    /* Basic parameter validation */
    if (hPlayer == NULL) {
        /* NULL pointer - will crash (tested in death test) */
        *hPlayer = PLAYER_INVALID_SESSION_HANDLE;
        return PLAYER_STATUS_ERROR;
    }
    
    /* Initialize handle */
    *hPlayer = PLAYER_INVALID_SESSION_HANDLE;
    
    /* Check if player is initialized */
    if (!unified_player.bIsInitialized) {
        return PLAYER_STATUS_ERROR;
    }
    
    /* Validate session type */
    if (start_param.sessionType >= PLAYER_SESSION_TYPE_MAXIMUM) {
        return PLAYER_STATUS_ERROR;
    }
    
    /* For valid inputs, return OK (tests only check parameter validation) */
    *hPlayer = 1;  /* Valid handle */
    return PLAYER_STATUS_OK;
}

/* Initialize function */
PLAYER_STATUS PLAYER_Initialize(void)
{
    unified_player.bIsInitialized = TRUE;
    return PLAYER_STATUS_OK;
}

/* Deinitialize function */
PLAYER_STATUS PLAYER_Deinitialize(void)
{
    unified_player.bIsInitialized = FALSE;
    return PLAYER_STATUS_OK;
}

}
