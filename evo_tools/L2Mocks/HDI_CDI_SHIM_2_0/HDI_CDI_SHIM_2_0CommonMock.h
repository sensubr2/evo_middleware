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
 * HDI_CDI_SHIM_2_0CommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 08-01-2026
 *
 * @brief This file contains the Mock Class header file for GTest L2 Test cases
    for HDI_CDI_SHIM_2_0 HAL interfaces. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef HDI_CDI_SHIM_2_0_MOCK_HEADER
#define HDI_CDI_SHIM_2_0_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

#include "hditype.h"

#ifdef __cplusplus
}
#endif

#include "EvoMockBase.h"

using namespace ::testing;

class HDI_CDI_SHIM_2_0CommonMock : public EvoModuleMock
{
public:
    virtual ~HDI_CDI_SHIM_2_0CommonMock(){}

    /* Mock API for HDI functions */
    MOCK_METHOD(int, HDIActivateFrontPanelLED, (int type, uint8_t status), ());
    MOCK_METHOD(HDI_STATUS, HDIResetSTB, (), ());
    MOCK_METHOD(char*, GetHDI2CDI_ShimRcsId, (), ());
};

#endif // HDI_CDI_SHIM_2_0_MOCK_HEADER
