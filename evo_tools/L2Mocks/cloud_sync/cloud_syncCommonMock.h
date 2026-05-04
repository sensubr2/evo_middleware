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
 * cloud_syncCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-06-2025
 *
 * @brief This file contains the Mock class header file for GTest L1 Test cases
    for cloudsync.h file. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef CLOUDSYNC_MOCK_HEADER
#define CLOUDSYNC_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
#include "apitype.h"
#include "system_common.h"


#include "cloudsync.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

/**
 * @class cloud_syncCommonMock
 * @brief Mock class for all public APIs in cloud_sync
 */
class cloud_syncCommonMock : public EvoModuleMock
{
public:
    virtual ~cloud_syncCommonMock(){}

    // Mock APIs for cloudsync.h public functions
    MOCK_METHOD(SYSTEM_STATUS, CLOUD_SYNC_Init, (), ());
    MOCK_METHOD(void, CLOUD_SYNC_Term, (), ());
    MOCK_METHOD(void, CLOUD_SYNC_PvrModeChanged, (uint32_t new_mode), ());
    MOCK_METHOD(void, CLOUD_SYNC_NotifyFTIDone, (), ());
    MOCK_METHOD(void, CLOUD_SYNC_DeploymentModeSynced, (), ());
};

#endif /* CLOUDSYNC_MOCK_HEADER */