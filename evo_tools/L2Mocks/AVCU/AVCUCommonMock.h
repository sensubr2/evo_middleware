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
 * AVCUCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 20-01-2026
 *
 * @brief This file contains the Mock class header file for GTest L2 Test cases
    for AVCU module. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef AVCU_MOCK_HEADER
#define AVCU_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "avcu_common.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

/**
 * @class AVCUCommonMock
 * @brief Mock class for all public APIs in AVCU module
 */
class AVCUCommonMock : public EvoModuleMock
{
public:
    virtual ~AVCUCommonMock(){}

    // Mock APIs for AVCU session management
    MOCK_METHOD(SYSTEM_STATUS, AVCU_API_SessionCleanUp, (uint32_t sessionHandle), ());
};

#endif /* AVCU_MOCK_HEADER */
