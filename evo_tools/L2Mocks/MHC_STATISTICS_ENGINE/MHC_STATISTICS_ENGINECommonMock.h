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
 * MHC_STATISTICS_ENGINECommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 21-01-2026
 *
 * @brief This file contains the Mock class header file for GTest L2 Test cases
    for sequery.h file. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef MHC_STATISTICS_ENGINE_MOCK_HEADER
#define MHC_STATISTICS_ENGINE_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Statistics Engine Query Includes */
#include "seevent.h"
#include "setypes.h"
#include "sequery.h"
#include "sedbm.h"
#include "seconfig.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

/**
 * @class MHC_STATISTICS_ENGINECommonMock
 * @brief Mock class for all public APIs in sequery.h
 */
class MHC_STATISTICS_ENGINECommonMock : public EvoModuleMock
{
public:
    virtual ~MHC_STATISTICS_ENGINECommonMock(){}

    /* Mock APIs for Query Operations */
    MOCK_METHOD(SESTATUS, SEQUERYAPI_GetList, (SE_LIST_PARAM *list_param, SEUSHORT start_index, SEUSHORT *num_items, void *memory), ());

    /* Mock APIs for Config Operations */
    MOCK_METHOD(SESTATUS, SECONFIGAPI_GetConfigParam, (SE_CFG_TYPE cfg_type, void *param), ());
};

#endif /* MHC_STATISTICS_ENGINE_MOCK_HEADER */
