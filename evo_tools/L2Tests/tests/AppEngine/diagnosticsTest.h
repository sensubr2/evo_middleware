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
 * diagnosticsTest.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 2025-07-01
 *
 * @brief Header file for L2 component test definitions for AppEngine
 *        diagnostics module.  Contains multi-mock class and test fixture
 *        declarations for diagnostics.c testing.
 *        Only external component mocks are used — AppEngine-internal
 *        functions run as real compiled code from src.mk.
 */

#ifndef DIAGNOSTICS_TEST_H
#define DIAGNOSTICS_TEST_H

#include "core_4_0CommonMock.h"

#ifdef __cplusplus
extern "C" {
#endif

#include <time.h>
#include <stdio.h>
#include <string.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apirtc.h"
#include "apidld.h"
#include "appmgr.h"
#include "apicontext.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "appbase.h"
#include "states.h"
#include "transportstream.h"
#include "istorage.h"
#include "system.h"
#include "appevent.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvappinit.h"
#include "streamstate.h"
#include "appenglog.h"
#include "diagnostics.h"

#ifdef __cplusplus
}
#endif

#include <gtest/gtest.h>
#include <gmock/gmock.h>

/*
 * Multi-mock class combining all required external mocks for AppEngine
 * diagnostics component testing.  Only Core_4_0CommonMock is needed
 * because APIGetDiagnosticParameter is the sole external call made by
 * ENGAPIGetHDMICECDiagInfo.  AppEngine-internal functions run as real
 * compiled code from src.mk and are not mocked.
 */
class AppEngineDiagnosticsMultiMock : public Core_4_0CommonMock
{
public:
    AppEngineDiagnosticsMultiMock();
    virtual ~AppEngineDiagnosticsMultiMock();
};

/*
 * L2 Component Test Fixture for AppEngine diagnostics module.
 * Tests component-level integration with real diagnostics.c source file.
 * Mocking: Core API (APIGetDiagnosticParameter).
 * Supports: ENGAPIGetHDMICECDiagInfo.
 */
class AppEngineDiagnosticsTest : public EvoBaseFixture<AppEngineDiagnosticsMultiMock>
{
public:
    void SetUp() override;
    void TearDown() override;

protected:
    /*
     * Get the Core API mock object for setting up expectations.
     */
    Core_4_0CommonMock& GetCoreMock();
};

#endif /* DIAGNOSTICS_TEST_H */
