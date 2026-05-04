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
 * mhc_sdlm_clientCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 20-01-2026
 *
 * @brief This file contains the Mock class header file for GTest L2 Test cases
    for mhc_sdlm_client module. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef MHC_SDLM_CLIENT_MOCK_HEADER
#define MHC_SDLM_CLIENT_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "apisdlm.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

/**
 * @class mhc_sdlm_clientCommonMock
 * @brief Mock class for all public APIs in mhc_sdlm_client module
 */
class mhc_sdlm_clientCommonMock : public EvoModuleMock
{
public:
    virtual ~mhc_sdlm_clientCommonMock(){}

    // Mock APIs for mhc_sdlm_client deployment management
    MOCK_METHOD(SDLM_API_STATUS, SDLM_API_Update_Deployment_Mode, (int deploymentMode), ());
};

#endif /* MHC_SDLM_CLIENT_MOCK_HEADER */
