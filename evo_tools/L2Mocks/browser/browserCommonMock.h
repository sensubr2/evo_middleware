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
 * browserCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 19-01-2026
 *
 * @brief This file contains the Mock class header file for GTest L2 Test cases
 * for browser. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef BROWSER_MOCK_HEADER
#define BROWSER_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

/* To add the Header included in the original browser files
    which are C headers
*/
#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
#include "apitype.h"
#include "apiofs.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

/**
 * @class browserCommonMock
 * @brief Mock class for all public APIs in browser
 */
class browserCommonMock : public EvoModuleMock
{
public:
    virtual ~browserCommonMock(){}

    /* Mock APIs for Browser Network Configuration */
    MOCK_METHOD(STATUS, Browser_StoreReturnPathConfig, (IP_NETWK_IFACE* config), ());
};

#endif /* BROWSER_MOCK_HEADER */
