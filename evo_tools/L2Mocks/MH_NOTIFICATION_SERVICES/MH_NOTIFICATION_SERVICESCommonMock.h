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
 * MH_NOTIFICATION_SERVICESCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 19-01-2026
 *
 * @brief This file contains the Mock Class header file for GTest L2 Test cases
    for MH_NOTIFICATION_SERVICES interfaces. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef MH_NOTIFICATION_SERVICES_MOCK_HEADER
#define MH_NOTIFICATION_SERVICES_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ANSI includes */
#include <stdio.h>
#include <string.h>

#include "rnc_cfg.h"

#ifdef __cplusplus
}
#endif

#include "EvoMockBase.h"

using namespace ::testing;

/**
 * @class MH_NOTIFICATION_SERVICESCommonMock
 * @brief Mock class for all public APIs in MH_NOTIFICATION_SERVICES
 */
class MH_NOTIFICATION_SERVICESCommonMock : public EvoModuleMock
{
public:
    virtual ~MH_NOTIFICATION_SERVICESCommonMock(){}

    /* Mock APIs for settings notification on bootup */
    MOCK_METHOD(void, SETTINGS_TMS_NotifySettingsOnBootup, (), ());
    
    /* Mock APIs for CPE configuration */
    MOCK_METHOD(RNC_CFG_STAT, RNC_CFG_SetCpeId, (uint32_t cpe_id), ());
};

#endif /* MH_NOTIFICATION_SERVICES_MOCK_HEADER */
