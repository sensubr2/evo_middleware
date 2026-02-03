/*
 * Copyright (c) Synamedia Limited 2026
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
 * StatEngineCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 20-01-2026
 *
 * @brief This file contains the Mock Class header file for GTest L2 Test cases
    for StatEngine interfaces. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef STATENGINE_MOCK_HEADER
#define STATENGINE_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ANSI includes */
#include <stdio.h>
#include <string.h>

#include "type.h"
#include "apitype.h"

/* Include actual source headers */
#include "setypes.h"
#include "sequery.h"
#include "sedbm.h"
#include "seinit.h"

#ifdef __cplusplus
}
#endif

#include "EvoMockBase.h"

using namespace ::testing;

/**
 * @class StatEngineCommonMock
 * @brief Mock class for all public APIs in StatEngine
 */
class StatEngineCommonMock : public EvoModuleMock
{
public:
    virtual ~StatEngineCommonMock(){}

    /* Mock APIs for SEDBM services */
    MOCK_METHOD(SESTATUS, SEDBM_GetSENVRAMRecoveryData, (SEUSHORT *recover_items, SEUBYTE *recover_count), ());
    
    /* Mock APIs for SEINIT services */
    MOCK_METHOD(SESTATUS, SEINIT_AddClient, (SE_CLIENT_PARAMS *client_params, SE_CLIENT_HANDLE *handle), ());
};

#endif /* STATENGINE_MOCK_HEADER */
