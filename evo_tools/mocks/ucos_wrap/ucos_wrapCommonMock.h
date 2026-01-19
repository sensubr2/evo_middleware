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
 * ucos_wrapCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 08-01-2026
 *
 * @brief This file contains the Mock Class header file for GTest L2 Test cases
    for ucos_wrap OS API interfaces. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef UCOS_WRAP_MOCK_HEADER
#define UCOS_WRAP_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef __cplusplus
}
#endif

#include "EvoMockBase.h"

using namespace ::testing;

class ucos_wrapCommonMock : public EvoModuleMock
{
public:
    virtual ~ucos_wrapCommonMock(){}

    /* Mock API for OS functions */
    MOCK_METHOD(void, OSTimeDly, (uint32_t ticks), ());
};

#endif // UCOS_WRAP_MOCK_HEADER
