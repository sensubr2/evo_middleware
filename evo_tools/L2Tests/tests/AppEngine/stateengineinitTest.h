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
 * stateengineinitTest.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 2026-07-31
 *
 * @brief Header file for L2 component test definitions for the AppEngine
 *        Statistics Engine init module.  Contains the multi-mock class and
 *        test fixture declarations for statengineinit.c testing.
 *
 *        Only external component mocks are used — statengineinit.c is
 *        compiled as real code via src.mk and is NOT mocked here.
 *
 *        External dependencies mocked:
 *          - SEQUERYAPI_GetList          (MHC_STATISTICS_ENGINECommonMock)
 *          - SECONFIGAPI_GetConfigParam  (MHC_STATISTICS_ENGINECommonMock)
 *          - All Core_4_0 APIs           (Core_4_0CommonMock)
 *
 *        Functions under test:
 *          - ENGAPIStatisticsEngineGetChannelLcnList  (statengineinit.h)
 *            (PopulateSEListParamFromChannelType is exercised indirectly)
 */

#ifndef STATEENGINEINIT_TEST_H
#define STATEENGINEINIT_TEST_H

#include "core_4_0CommonMock.h"
#include "MHC_STATISTICS_ENGINECommonMock.h"

#ifdef __cplusplus
extern "C" {
#endif

#include <time.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"

#include "setypes.h"
#include "sequery.h"
#include "seconfig.h"

#include "statengineinit.h"

#ifdef __cplusplus
}
#endif

#include <gtest/gtest.h>
#include <gmock/gmock.h>

/*
 * Multi-mock class combining all required external mocks for AppEngine
 * Statistics Engine init component testing.
 *
 * External dependencies mocked:
 *   - MHC_STATISTICS_ENGINECommonMock : SEQUERYAPI_GetList,
 *                                       SECONFIGAPI_GetConfigParam
 *   - Core_4_0CommonMock              : provides Core API stubs for the
 *                                       wider binary
 *
 * AppEngine-internal functions (statengineinit.c real code) are compiled
 * from src.mk and are NOT mocked here.
 */
class AppEngineStatEngineInitMultiMock : public Core_4_0CommonMock,
                                          public MHC_STATISTICS_ENGINECommonMock
{
public:
    AppEngineStatEngineInitMultiMock();
    virtual ~AppEngineStatEngineInitMultiMock();
};

/*
 * L2 Component Test Fixture for AppEngine statengineinit module.
 *
 * Tests component-level integration with real statengineinit.c source.
 * Mocking: Core API and MHC Statistics Engine external interfaces only.
 *
 * Functions under test:
 *   - ENGAPIStatisticsEngineGetChannelLcnList  (statengineinit.h)
 */
class AppEngineStatEngineInitTest :
    public EvoBaseFixture<AppEngineStatEngineInitMultiMock>
{
public:
    void SetUp() override;
    void TearDown() override;

protected:
    /*
     * Get the MHC Statistics Engine mock object for setting up expectations.
     * Used for SEQUERYAPI_GetList and SECONFIGAPI_GetConfigParam calls.
     */
    MHC_STATISTICS_ENGINECommonMock& GetStatEngineMock();

    /*
     * Get the Core API mock object for setting up expectations.
     */
    Core_4_0CommonMock& GetCoreMock();
};

#endif /* STATEENGINEINIT_TEST_H */
