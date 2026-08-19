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
 * statengineinitMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 31-07-2026
 *
 * @brief This file contains the Mock class header for GTest L1 test cases
 *        for statengineinit.c. It uses a unique class object to handle
 *        C to C++ call transition for the two StatEngine external
 *        dependencies: SECONFIGAPI_GetConfigParam and SEQUERYAPI_GetList.
 */

#ifndef STATENGINEINIT_MOCK_HEADER
#define STATENGINEINIT_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

/*
 * Include only the minimal set of headers required by the mock class
 * and by statengineinitTest.cpp. All other headers needed by the stub
 * implementations in statengineinit.cpp are included there directly.
 */
#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
#include "device.h"
#include "apitype.h"
#include "setypes.h"
#include "sequery.h"
#include "sedbm.h"
#include "seconfig.h"
#include "statengineinit.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

class AppEngine_stateengineinitMock : public EvoModuleMock
{
public:
    virtual ~AppEngine_stateengineinitMock() {}

    /* StatEngine config API mock - used by PopulateSEListParamFromChannelType
     * to retrieve the active user ID.
     *
     * NOTE: SEQUERYAPI_GetList is NOT mocked here because it is already
     * provided by AppEngine_OwrParserMock (owrparser.cpp).  Tests must set
     * SEQUERYAPI_GetList expectations on GetInstance<AppEngine_OwrParserMock>()
     * and include owrparserMock.h in the test fixture.                        */
    MOCK_METHOD(SESTATUS, SECONFIGAPI_GetConfigParam,
        (SE_CFG_TYPE cfg_type, void *param), ());
};

#endif /* STATENGINEINIT_MOCK_HEADER */
